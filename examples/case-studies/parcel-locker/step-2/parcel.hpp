#pragma once

#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "clock.hpp"
#include "types.hpp"

namespace locker {

// [snippet:parcel]
// The life of one parcel:
//   deposited -> picked_up  the customer opened the door with the code
//   deposited -> expired    the hold time ran out first
//   expired -> returned     a courier took it out to send it back
// picked_up and returned are final: nothing moves out of them.
enum class ParcelState { deposited, picked_up, expired, returned };

[[nodiscard]] constexpr std::string_view to_string(ParcelState state) {
    switch (state) {
        case ParcelState::deposited: return "deposited";
        case ParcelState::picked_up: return "picked up";
        case ParcelState::expired: return "expired";
        case ParcelState::returned: return "returned";
    }
    return "?";
}

// True if the table above allows a move from `from` to `to`.
[[nodiscard]] constexpr bool can_move(ParcelState from, ParcelState to) {
    switch (from) {
        case ParcelState::deposited:
            return to == ParcelState::picked_up || to == ParcelState::expired;
        case ParcelState::expired:
            return to == ParcelState::returned;
        case ParcelState::picked_up:
        case ParcelState::returned:
            return false;
    }
    return false;
}

// The bank's record of one parcel, from deposit until long after it has
// gone: the record stays so that a reused code can be told apart from a
// wrong one. A value type, kept by value in the bank's vector.
class Parcel {
public:
    Parcel(ParcelId id, ParcelInfo info, CompartmentNumber compartment, std::string code,
           TimePoint deposited_at, TimePoint expires_at)
        : id_(id),
          info_(std::move(info)),  // take over the strings instead of copying them again
          compartment_(compartment),
          code_(std::move(code)),
          deposited_at_(deposited_at),
          expires_at_(expires_at) {}

    [[nodiscard]] ParcelId id() const { return id_; }
    [[nodiscard]] const ParcelInfo& info() const { return info_; }
    [[nodiscard]] CompartmentNumber compartment() const { return compartment_; }
    [[nodiscard]] const std::string& code() const { return code_; }
    [[nodiscard]] TimePoint deposited_at() const { return deposited_at_; }
    [[nodiscard]] TimePoint expires_at() const { return expires_at_; }
    [[nodiscard]] ParcelState state() const { return state_; }

    // Still waiting, but its time is up. The boundary counts as expired:
    // at exactly expires_at the code no longer works, so "valid for 48
    // hours" means valid until one moment before the 48 hours are up.
    [[nodiscard]] bool is_overdue(TimePoint now) const {
        return state_ == ParcelState::deposited && now >= expires_at_;
    }

    // Makes one move from the table; an illegal move throws
    // std::logic_error and changes nothing.
    void move_to(ParcelState next) {
        if (!can_move(state_, next)) throw std::logic_error("illegal parcel move");
        state_ = next;
    }

private:
    ParcelId id_;
    ParcelInfo info_;
    CompartmentNumber compartment_;
    std::string code_;
    TimePoint deposited_at_;
    TimePoint expires_at_;
    ParcelState state_ = ParcelState::deposited;
};
// [/snippet:parcel]

}  // namespace locker
