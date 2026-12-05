#pragma once

#include <chrono>
#include <cstddef>
#include <map>
#include <memory>
#include <optional>

#include <string>
#include <utility>
#include <vector>

#include "catalog.hpp"
#include "clock.hpp"
#include "message.hpp"
#include "preferences.hpp"
#include "rate_limiter.hpp"

#include "sender.hpp"

namespace notify {

// [snippet:delivery]
// How hard to try. The defaults give at most four attempts, with waits
// of 30 s, 60 s, and 120 s between them. std::chrono::seconds is a
// number of seconds with the unit in its type, so a wait cannot be
// mixed up with a count or with minutes by accident.
struct RetryPolicy {
    int max_attempts = 4;  // including the first
    std::chrono::seconds first_delay{30};
    std::chrono::seconds max_delay{600};
};

// The wait after attempt number `attempt` failed (1 for the first):
// first_delay, doubled for each attempt before it, never above max_delay.
// With the defaults: 30 s after attempt 1, 60 s after 2, 120 s after 3.
// If more attempts were allowed it would go on 240 s, 480 s, then 600 s
// (the cap) after attempt 6 and every later one.
[[nodiscard]] std::chrono::seconds backoff(const RetryPolicy& policy, int attempt);

// Where one delivery stands. pending is the only one that changes
// later; the others are final. duplicate is only ever reported to the
// caller, never stored (the first record keeps its own outcome).
enum class Outcome {
    pending,     // waiting to be tried again
    sent,        // the provider accepted it
    failed,      // rejected, or still failing after the last attempt
    turned_off,  // the user turned this kind off on this channel
    no_address,  // the user has no address on this channel
    duplicate,   // this notification id was already handled on this channel
};

[[nodiscard]] std::string_view to_string(Outcome outcome) noexcept;

// What happened to one notification on one channel.
struct Delivery {
    std::string id;  // the notification's id
    Channel channel = Channel::email;
    Outcome outcome = Outcome::pending;
    int attempts = 0;    // calls to the provider so far
    std::string detail;  // the last provider reason, if any
    TimePoint updated;   // when the outcome last changed
};
// [/snippet:delivery]

// [snippet:notifier]
// Turns a notification into one message per channel, sends each through
// that channel's Sender, and retries the ones that may work later.
// It owns its senders. The catalog, the preferences, and the clock are
// not owned and must outlive the notifier.
//
// Each (notification id, channel) is handled once: a repeat of an id is
// a duplicate, so a caller may safely call again after a crash or a
// timeout. Retries are not made by sleeping: a failed attempt is
// scheduled, and run_due makes the attempts whose time has come. The
// service calls run_due from a timer.
//
// A delivery of a kind that is not required may be held before an
// attempt: a text or a push during the user's quiet hours waits for them
// to end, and any message over the channel's rate limit waits for room.
// A hold is not an attempt, so it does not use up a retry.
//
// Thread safety: not safe. One thread calls notify and run_due.
class Notifier {
public:
    // Throws std::invalid_argument for a null sender, two senders for one
    // channel, a retry policy with no attempts, a first delay that is not
    // positive, or a max delay below the first, or a rate limit that
    // RateLimiter rejects.
    Notifier(const Catalog& catalog, const Preferences& preferences, const Clock& clock,
             RetryPolicy retry, RateLimits limits, std::vector<std::unique_ptr<Sender>> senders);

    // Decides, for each channel of the kind, whether to send, renders the
    // message, and makes the first attempt now. Returns one Delivery per
    // channel of the kind, in channel order.
    // Throws std::invalid_argument for an empty id or user, an unknown
    // kind, or a template field missing from n.fields. Then nothing has
    // been sent or recorded, on any channel.
    std::vector<Delivery> notify(const Notification& n);

    // Makes every attempt that is due now. Returns how many it made; a
    // delivery that is held again is not counted.
    std::size_t run_due();

    // The record for one notification on one channel; nullptr if none.
    [[nodiscard]] const Delivery* find(const std::string& id, Channel channel) const;
    [[nodiscard]] std::size_t pending() const noexcept { return due_.size(); }

private:
    // One delivery's name: (notification id, channel). std::pair compares
    // the id first, then the channel, so it can be a std::map key.
    using Key = std::pair<std::string, Channel>;
    // Everything kept for one delivery: what to report, and what to send.
    struct Record {
        Delivery delivery;
        Message message;  // kept until the outcome is final
        std::string user;       // whose quiet hours and rate limit apply
        bool required = false;  // a required kind is never held
    };

    // True if the provider was called (whatever it answered), false if
    // the delivery was held instead.
    bool attempt(Record& record);
    // The time to wait until, or std::nullopt (an empty optional) if the
    // delivery may go now.
    [[nodiscard]] std::optional<TimePoint> held_until(Record& record, TimePoint now);
    // The sender for a channel. Throws std::invalid_argument if there is
    // none, which notify uses as its "every channel has a sender" check.
    [[nodiscard]] Sender& sender_for(Channel channel) const;

    // Pointers, not references, to what is not owned: shared, read only
    // (const), and required to outlive the notifier.
    const Catalog* catalog_;
    const Preferences* preferences_;
    const Clock* clock_;
    RetryPolicy retry_;
    RateLimiter limiter_;  // owned: the log of what each user was recently sent

    // The senders, owned: std::unique_ptr deletes each adapter when the
    // notifier is destroyed. One per channel, looked up by channel.
    std::map<Channel, std::unique_ptr<Sender>> senders_;
    std::map<Key, Record> records_;        // every delivery ever decided
    std::multimap<TimePoint, Key> due_;    // pending deliveries, by when to try again
    // due_ is a multimap: sorted by time, so begin() is always the
    // earliest, and it may hold several keys for the same time. A
    // std::map would allow only one delivery per moment.
};
// [/snippet:notifier]

}  // namespace notify
