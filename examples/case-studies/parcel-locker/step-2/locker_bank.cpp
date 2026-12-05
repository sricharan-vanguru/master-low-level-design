#include "locker_bank.hpp"

#include <algorithm>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace locker {

std::string_view to_string(DepositRefusal refusal) {
    switch (refusal) {
        case DepositRefusal::no_free_compartment: return "no free compartment of that size or larger";
        case DepositRefusal::no_unique_code: return "could not get a new code";
    }
    return "?";
}

std::string_view to_string(PickupRefusal refusal) {
    switch (refusal) {
        case PickupRefusal::unknown_code: return "unknown code";
        case PickupRefusal::code_already_used: return "code already used";
        case PickupRefusal::code_expired: return "code expired";
    }
    return "?";
}

std::string_view customer_message(PickupRefusal) {
    // The parameter has no name: every refusal gets the same words.
    return "This code cannot be used. Check it, or contact customer service.";
}

LockerBank::LockerBank(const std::vector<Size>& layout, std::chrono::seconds hold_time,
                       const Clock& clock, CodeSource& codes)
    : hold_time_(hold_time), clock_(&clock), codes_(&codes) {
    if (layout.empty()) throw std::invalid_argument("a locker bank needs compartments");
    if (hold_time.count() <= 0) throw std::invalid_argument("hold time must be positive");
    compartments_.reserve(layout.size());
    for (std::size_t i = 0; i < layout.size(); ++i) {
        compartments_.emplace_back(i + 1, layout[i]);  // numbers start at 1
    }
}

const Compartment& LockerBank::compartment(CompartmentNumber number) const {
    if (number == 0 || number > compartments_.size()) throw std::out_of_range("no such compartment");
    return compartments_[number - 1];
}

const Parcel& LockerBank::parcel(ParcelId id) const {
    if (id.value == 0 || id.value > parcels_.size()) throw std::out_of_range("no such parcel");
    return parcels_[id.value - 1];
}

// The private versions that allow changes reuse the checks above. The
// const_cast is safe because `this` is not really const here: we only went
// through the const function to share its check.
Compartment& LockerBank::slot(CompartmentNumber number) {
    return const_cast<Compartment&>(std::as_const(*this).compartment(number));
}

Parcel& LockerBank::record(ParcelId id) {
    return const_cast<Parcel&>(std::as_const(*this).parcel(id));
}

std::size_t LockerBank::free_count(Size size) const {
    std::size_t count = 0;
    for (const Compartment& c : compartments_) {
        if (c.size() == size && c.state() == CompartmentState::free) ++count;
    }
    return count;
}

// [snippet:find-free]
// The upgrade rule (the step 2 change): try the parcel's own size first;
// if none of that size is free, try the next larger size, then the next.
// The first size with a free compartment wins, and within it the
// lowest-numbered one. A parcel never goes in a smaller compartment.
// Returns nullptr when no compartment of the parcel's size or larger is free.
//
// The cost: a small parcel in a large compartment takes the space a large
// parcel needed. A large parcel that arrives later may be refused, even
// if the small compartments have emptied since. The rule trades that
// risk for not turning a small parcel away now. A bank that sees many
// large parcels might keep the last large compartment for large parcels
// only.
Compartment* LockerBank::find_free(Size size) {
    for (const Size candidate : all_sizes) {
        if (candidate < size) continue;  // too small for this parcel
        for (Compartment& c : compartments_) {
            if (c.size() == candidate && c.state() == CompartmentState::free) return &c;
        }
    }
    return nullptr;
}
// [/snippet:find-free]

bool LockerBank::add_listener(LockerListener& listener) {
    if (notify_depth_ > 0) throw std::logic_error("cannot add a listener while sending events");
    if (std::find(listeners_.begin(), listeners_.end(), &listener) != listeners_.end()) return false;
    listeners_.push_back(&listener);  // may throw std::bad_alloc; the list is then unchanged
    return true;
}

bool LockerBank::remove_listener(LockerListener& listener) {
    if (notify_depth_ > 0) throw std::logic_error("cannot remove a listener while sending events");
    const auto it = std::find(listeners_.begin(), listeners_.end(), &listener);
    if (it == listeners_.end()) return false;
    listeners_.erase(it);  // keeps the others in the order they were added
    return true;
}

// Every code ever issued stays on its parcel's record, so a code that was
// used or has expired is still found (and refused with its own reason).
// A linear search: fine for a sketch. A real bank would keep an index from
// code to parcel and delete old records after a while.
Parcel* LockerBank::find_by_code(std::string_view code) {
    for (Parcel& p : parcels_) {
        if (p.code() == code) return &p;
    }
    return nullptr;
}

// push_back below gives the strong guarantee (all or nothing) when a
// Parcel can be copied, or moved without throwing. Parcel is both: its
// members are strings and plain values. This line makes the compiler check
// the second, so the guarantee survives even if Parcel later becomes
// move-only, and a growing vector moves the records instead of copying.
static_assert(std::is_nothrow_move_constructible_v<Parcel>);

// [snippet:deposit]
// Every step that can fail or throw comes before the first change, so a
// refusal or an exception leaves the bank exactly as it was. The event is
// built before the change too (it copies strings, which may throw), and
// sent after it, when the bank is in its new state.
DepositResult LockerBank::deposit(const ParcelInfo& info) {
    // 1. Choose the compartment. Nothing has changed yet.
    Compartment* chosen = find_free(info.size);
    if (chosen == nullptr) return DepositRefusal::no_free_compartment;

    // 2. Get a code that no parcel has had. next_code() may throw; if it
    //    does, the exception leaves here and nothing has changed.
    std::string code;
    bool unique = false;
    for (int attempt = 0; attempt < code_attempts && !unique; ++attempt) {
        code = codes_->next_code();
        unique = find_by_code(code) == nullptr;
    }
    if (!unique) return DepositRefusal::no_unique_code;

    // 3. Build the record and the event. Copying the strings may throw
    //    std::bad_alloc; still nothing has changed.
    const TimePoint now = clock_->now();
    const ParcelId id{parcels_.size() + 1};
    const bool upgraded = chosen->size() != info.size;
    Parcel parcel(id, info, chosen->number(), code, now, now + hold_time_);
    const Deposited event{id, chosen->number(), info.recipient, code, now + hold_time_, upgraded};

    // 4. Commit. push_back is the last step that can throw (it may need a
    //    bigger buffer), and if it throws the vector is left unchanged.
    //    After it, nothing can fail: chosen is free, so occupy() succeeds.
    parcels_.push_back(std::move(parcel));
    chosen->occupy(id);

    // 5. Tell the listeners. notify() cannot throw.
    notify([&event](LockerListener& listener) { listener.on_deposited(event); });
    return Receipt{id, chosen->number(), std::move(code), now + hold_time_, upgraded};
}
// [/snippet:deposit]

// [snippet:pick-up]
PickupResult LockerBank::pick_up(std::string_view code) {
    Parcel* parcel = find_by_code(code);
    if (parcel == nullptr) return PickupRefusal::unknown_code;

    switch (parcel->state()) {
        case ParcelState::picked_up: return PickupRefusal::code_already_used;
        case ParcelState::expired:
        case ParcelState::returned: return PickupRefusal::code_expired;
        case ParcelState::deposited: break;  // still waiting: go on below
    }

    // Waiting, but its time is up (at expires_at exactly counts): record
    // that it expired, and keep the door shut. It stays in the compartment
    // for a courier to collect. As in deposit, each event is built before
    // the change it reports and sent after it.
    const TimePoint now = clock_->now();
    if (parcel->is_overdue(now)) {
        const Expired event{parcel->id(), parcel->compartment(), parcel->info().recipient, now};
        parcel->move_to(ParcelState::expired);
        notify([&event](LockerListener& listener) { listener.on_expired(event); });
        return PickupRefusal::code_expired;
    }

    // The one way a customer opens a door: the parcel is picked up, which
    // also makes its code single use, and the compartment is free again.
    const PickedUp event{parcel->id(), parcel->compartment(), parcel->info().recipient, now};
    parcel->move_to(ParcelState::picked_up);
    slot(parcel->compartment()).release();
    notify([&event](LockerListener& listener) { listener.on_picked_up(event); });
    return Opened{event.parcel, event.compartment};
}
// [/snippet:pick-up]

// [snippet:expiry]
// Only parcels still in a compartment can expire, so this walks the
// compartments (a fixed, small number) rather than every parcel ever.
// It fills both lists first, because adding to a vector may throw, and
// changes states only after: an exception leaves no parcel half done. Then
// it sends one event per parcel. A parcel moves to expired once, so its
// event is sent once, whether the move happens here or in pick_up.
std::vector<ParcelId> LockerBank::expire_overdue() {
    const TimePoint now = clock_->now();
    std::vector<ParcelId> due;
    std::vector<Expired> events;
    for (const Compartment& c : compartments_) {
        // `if (init; condition)`: id is the parcel inside, if any.
        if (const auto id = c.parcel(); id && parcel(*id).is_overdue(now)) {
            due.push_back(*id);
            events.push_back(Expired{*id, c.number(), parcel(*id).info().recipient, now});
        }
    }
    for (const ParcelId id : due) record(id).move_to(ParcelState::expired);
    for (const Expired& event : events) {
        notify([&event](LockerListener& listener) { listener.on_expired(event); });
    }
    return due;
}

std::vector<Opened> LockerBank::collect_expired() {
    static_cast<void>(expire_overdue());  // the list is not needed here, only the effect

    std::vector<Opened> opened;  // as above: build the list, then change
    for (const Compartment& c : compartments_) {
        if (const auto id = c.parcel(); id && parcel(*id).state() == ParcelState::expired) {
            opened.push_back(Opened{*id, c.number()});
        }
    }
    for (const Opened& o : opened) {
        record(o.parcel).move_to(ParcelState::returned);
        slot(o.compartment).release();
    }
    return opened;
}
// [/snippet:expiry]

bool LockerBank::take_out_of_service(CompartmentNumber number) {
    Compartment& c = slot(number);  // throws std::out_of_range for a bad number
    if (c.state() != CompartmentState::free) return false;
    c.take_out_of_service();
    return true;
}

bool LockerBank::return_to_service(CompartmentNumber number) {
    Compartment& c = slot(number);
    if (c.state() != CompartmentState::out_of_service) return false;
    c.return_to_service();
    return true;
}

}  // namespace locker
