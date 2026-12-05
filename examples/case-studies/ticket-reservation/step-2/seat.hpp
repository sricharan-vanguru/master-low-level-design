#pragma once

#include <compare>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

namespace tickets {

// [snippet:seat-state]
// The three states a seat can be in. A seat is held for one customer for a
// few minutes while they pay; the hold's expiry time lives in the hold (see
// Hold in booking.hpp), because every seat in one hold expires together.
enum class SeatState { available, held, booked };

inline std::string_view to_string(SeatState state) {
    switch (state) {
        case SeatState::available: return "available";
        case SeatState::held: return "held";
        case SeatState::booked: return "booked";
    }
    return "?";
}

// The only legal moves:
//   available -> held       a customer holds it
//   held      -> available  the hold is released, expires, or payment fails
//   held      -> booked     the hold is confirmed after payment
// A booked seat never changes (there is no cancellation), and a seat can
// never go straight from available to booked: it must be held first, so
// every booking went through a hold and a payment.
constexpr bool can_move(SeatState from, SeatState to) {
    switch (from) {
        case SeatState::available: return to == SeatState::held;
        case SeatState::held: return to == SeatState::available || to == SeatState::booked;
        case SeatState::booked: return false;
    }
    return false;
}
// [/snippet:seat-state]

// A seat's name as printed on the ticket: row letter and number, "A1".
// <=> = default compares row first and then number, which is the order
// seats are listed and searched in.
struct SeatId {
    char row = 'A';
    int number = 1;
    auto operator<=>(const SeatId&) const = default;
};

inline std::string to_string(SeatId seat) { return seat.row + std::to_string(seat.number); }

// Names one hold within one show. The value 0 is never handed out, so a
// default HoldId means "no hold".
struct HoldId {
    std::uint64_t value = 0;
    auto operator<=>(const HoldId&) const = default;
};

// [snippet:seat]
// One seat: its state and, while it is held or booked, which hold owns it.
// The state can change only through hold, release, and book, and each of
// those goes through move_to, which refuses an illegal move. The Show
// checks every rule before calling these, so a throw here means a bug in
// the Show, not a customer mistake; that is why it is std::logic_error.
class Seat {
public:
    [[nodiscard]] SeatState state() const { return state_; }
    // The hold that owns the seat; HoldId{} while the seat is available.
    [[nodiscard]] HoldId holder() const { return holder_; }

    void hold(HoldId by) {
        move_to(SeatState::held);
        holder_ = by;
    }
    void release() {
        move_to(SeatState::available);
        holder_ = HoldId{};
    }
    // Keeps holder_, so a booked seat still says which hold became its booking.
    void book() { move_to(SeatState::booked); }

private:
    void move_to(SeatState next) {
        if (!can_move(state_, next)) {
            throw std::logic_error("illegal seat move from " + std::string(to_string(state_)) +
                                   " to " + std::string(to_string(next)));
        }
        state_ = next;
    }

    SeatState state_ = SeatState::available;
    HoldId holder_;
};
// [/snippet:seat]

}  // namespace tickets
