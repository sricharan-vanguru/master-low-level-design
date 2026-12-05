#include "notifier.hpp"

#include <algorithm>
#include <stdexcept>

namespace notify {

std::chrono::seconds backoff(const RetryPolicy& policy, int attempt) {
    std::chrono::seconds delay = policy.first_delay;
    for (int i = 1; i < attempt && delay < policy.max_delay; ++i) delay *= 2;
    return std::min(delay, policy.max_delay);
}

std::string_view to_string(Outcome outcome) noexcept {
    switch (outcome) {
        case Outcome::pending: return "pending";
        case Outcome::sent: return "sent";
        case Outcome::failed: return "failed";
        case Outcome::turned_off: return "turned off";
        case Outcome::no_address: return "no address";
        case Outcome::duplicate: return "duplicate";
    }
    return "?";
}

Notifier::Notifier(const Catalog& catalog, const Preferences& preferences, const Clock& clock,
                   RetryPolicy retry, RateLimits limits, std::vector<std::unique_ptr<Sender>> senders)
    : catalog_(&catalog),
      preferences_(&preferences),
      clock_(&clock),
      retry_(retry),
      limiter_(std::move(limits)) {
    if (retry_.max_attempts < 1 || retry_.first_delay.count() <= 0 || retry_.max_delay < retry_.first_delay) {
        throw std::invalid_argument("a retry policy needs an attempt and positive, ordered delays");
    }
    for (auto& sender : senders) {
        if (!sender) throw std::invalid_argument("a null sender");
        const Channel channel = sender->channel();
        if (!senders_.try_emplace(channel, std::move(sender)).second) {
            throw std::invalid_argument("two senders for " + std::string(to_string(channel)));
        }
    }
}

// [snippet:notify]
// Two loops: the first decides and renders every channel and may throw;
// the second stores and sends, and does not throw for anything in the
// caller's input. The result has one Delivery per channel of the kind.
std::vector<Delivery> Notifier::notify(const Notification& n) {
    if (n.id.empty() || n.user.empty()) throw std::invalid_argument("a notification needs an id and a user");
    const Kind* kind = catalog_->find(n.kind);
    if (kind == nullptr) throw std::invalid_argument("unknown kind: " + n.kind);
    const Contact* contact = preferences_->contact(n.user);  // nullptr: no details at all
    const TimePoint now = clock_->now();  // one time for every record made by this call

    // Decide and render every channel first. A missing field or sender
    // then fails the whole call before anything is sent or recorded.
    std::vector<Record> decided;  // local: thrown away untouched if anything below throws
    // Each map entry is unpacked into `channel` and its `text` (subject
    // and body templates), in Channel order: email, sms, push.
    for (const auto& [channel, text] : kind->channels) {
        // A new record, filled in member order: pending, no attempts yet,
        // no detail, made now, and an empty message for the moment. It also
        // remembers the user and whether the kind is required, for the holds.
        Record record{Delivery{n.id, channel, Outcome::pending, 0, "", now}, Message{}, n.user, kind->required};
        // `to` is left empty for now; it is filled in only if the message
        // will really be sent. render throws for a missing field.
        Message message{n.id, channel, "", text.subject.render(n.fields), text.body.render(n.fields)};
        // Called only for its check; static_cast<void> drops the unused
        // [[nodiscard]] result on purpose.
        static_cast<void>(sender_for(channel));  // throws if there is none
        // The checks, in order; the first that matches decides. The
        // `if (init; condition)` form declares `earlier` for this if-else
        // chain only. In the third check, || stops at the first true part,
        // so *contact is read only when contact is not null.
        if (const auto earlier = records_.find(Key{n.id, channel}); earlier != records_.end()) {
            record.delivery.outcome = Outcome::duplicate;
            // "already sent", "already pending": what the first call led to.
            record.delivery.detail = "already " + std::string(to_string(earlier->second.delivery.outcome));
        } else if (!kind->required && preferences_->is_off(n.user, n.kind, channel)) {
            record.delivery.outcome = Outcome::turned_off;
        } else if (contact == nullptr || address(*contact, channel).empty()) {
            record.delivery.outcome = Outcome::no_address;
        } else {
            // Copy the address now, so a later change to the user's
            // details does not change a retry. The outcome stays pending.
            message.to = address(*contact, channel);
            record.message = std::move(message);  // moved, not copied: message is not used again
        }
        decided.push_back(std::move(record));
    }

    // Then act. A duplicate is reported, not recorded: the first record stays.
    std::vector<Delivery> result;
    // Record& (not a copy): each record is moved out of `decided` below.
    for (Record& record : decided) {
        if (record.delivery.outcome == Outcome::duplicate) {
            result.push_back(std::move(record.delivery));
            continue;
        }
        const Key key{n.id, record.delivery.channel};
        // emplace returns a pair: an iterator to the entry, and whether it
        // was added. .first->second is the Record now inside records_. The
        // first loop found no record for this key, so it is always added.
        // A std::map never moves its entries, so `stored` stays valid.
        Record& stored = records_.emplace(key, std::move(record)).first->second;
        // The first try, now; it may be held instead, and notify does not
        // need to know which, so the bool is dropped.
        if (stored.delivery.outcome == Outcome::pending) static_cast<void>(attempt(stored));
        result.push_back(stored.delivery);  // a copy: the caller's answer, the record stays here
    }
    return result;
}
// [/snippet:notify]

// [snippet:attempt]
// Returns false if the delivery was held instead.
// As in step 1, one try at one delivery, and every way out either ends
// the delivery or puts it back in due_. New: before calling the
// provider, a delivery that is not required may be held. A hold puts it
// back in due_ for later and changes neither its attempt count nor its
// outcome (still pending); only its detail says why it waits.
bool Notifier::attempt(Record& record) {
    const TimePoint now = clock_->now();
    Delivery& delivery = record.delivery;  // a reference: changes go into the stored record
    if (!record.required) {
        // `later` is a std::optional: it converts to true only if it holds
        // a time, and *later reads that time.
        if (const std::optional<TimePoint> later = held_until(record, now)) {
            due_.emplace(*later, Key{delivery.id, delivery.channel});
            return false;  // nothing was sent, so no attempt is counted
        }
    }
    ++delivery.attempts;  // counted only now, once the provider will really be called
    SendResult result;    // overwritten below on every path
    try {
        result = sender_for(delivery.channel).send(record.message);
    } catch (const std::exception& error) {
        // An adapter that throws (a bug, or std::bad_alloc) is treated as
        // "may work later", with the exception's message as the detail.
        result = {SendStatus::retry_later, error.what()};
    } catch (...) {  // `...` catches anything else, even a thrown non-exception
        result = {SendStatus::retry_later, "unknown exception"};
    }
    delivery.detail = std::move(result.detail);  // result is not needed after this
    delivery.updated = now;
    switch (result.status) {
        case SendStatus::sent:
            delivery.outcome = Outcome::sent;
            // Only a sent message counts toward the limit, required ones
            // too; a rejected or failed try does not.
            limiter_.record(record.user, delivery.channel, now);
            break;
        case SendStatus::rejected:
            delivery.outcome = Outcome::failed;
            break;
        case SendStatus::retry_later:
            // Attempts left: schedule the next one after the backoff for
            // this attempt number (30 s after the first, by default).
            if (delivery.attempts < retry_.max_attempts) {
                delivery.outcome = Outcome::pending;
                due_.emplace(now + backoff(retry_, delivery.attempts), Key{delivery.id, delivery.channel});
                return true;  // keep the message for the next attempt
            }
            // That was the last attempt: give up, keeping the last reason.
            delivery.outcome = Outcome::failed;
            delivery.detail = "gave up after " + std::to_string(delivery.attempts) + " attempts: " + delivery.detail;
            break;
    }
    record.message = Message{};  // the outcome is final: the text is no longer needed
    return true;
}

// When a delivery must wait: through the user's quiet hours (texts and
// pushes only), then until the channel's rate limit has room. Preferences
// are read now, not when notify was called, so a change to quiet hours
// applies to deliveries already waiting.
std::optional<TimePoint> Notifier::held_until(Record& record, TimePoint now) {
    Delivery& delivery = record.delivery;
    if (delivery.channel != Channel::email) {  // email is never held for quiet hours
        // Each `if (declaration)` runs its body only if the value is true:
        // a non-null pointer (the user has quiet hours), then an optional
        // that holds a time (now is inside them).
        if (const QuietHours* quiet = preferences_->quiet_hours(record.user)) {
            if (const std::optional<TimePoint> end = quiet_until(*quiet, now)) {
                delivery.detail = "held for quiet hours";
                return end;
            }
        }
    }
    // next_slot returns now when there is room, so "later than now" means
    // the window is full.
    if (const TimePoint slot = limiter_.next_slot(record.user, delivery.channel, now); slot > now) {
        delivery.detail = "held by the rate limit";
        return slot;
    }
    return std::nullopt;  // no reason to wait: attempt it now
}

// Called from a timer. Takes the earliest entries in due_, one at a
// time, while they are due (at or before now), and attempts each.
std::size_t Notifier::run_due() {
    const TimePoint now = clock_->now();  // read once: an attempt scheduled now is for later
    std::size_t made = 0;
    // An attempt schedules its retry after now (every delay is positive),
    // and a hold ends after now, so this loop ends.
    while (!due_.empty() && due_.begin()->first <= now) {
        const Key key = due_.begin()->second;  // a copy, so erasing the entry cannot spoil it
        due_.erase(due_.begin());              // erased first: attempt may add a new entry
        // Counted only if the provider was really called, not for a hold.
        // records_.at(key) would throw if absent; every due key has a record.
        if (attempt(records_.at(key))) ++made;
    }
    return made;
}
// [/snippet:attempt]

const Delivery* Notifier::find(const std::string& id, Channel channel) const {
    const auto found = records_.find(Key{id, channel});
    return found == records_.end() ? nullptr : &found->second.delivery;
}

Sender& Notifier::sender_for(Channel channel) const {
    const auto found = senders_.find(channel);
    if (found == senders_.end()) throw std::invalid_argument("no sender for " + std::string(to_string(channel)));
    return *found->second;
}

}  // namespace notify
