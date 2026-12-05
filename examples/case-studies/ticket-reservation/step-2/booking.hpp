#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "clock.hpp"
#include "result.hpp"
#include "seat.hpp"

namespace tickets {

// Money is a whole number of cents, so adding prices never rounds.
using Cents = std::int64_t;
using ShowId = std::string;
// Chosen by the client, once per attempt to pay, and sent again unchanged
// on a retry. It is what makes confirm safe to repeat (see Show::begin_confirm).
using RequestId = std::string;

// [snippet:values]
// What a customer gets back from a successful hold: which seats, until
// when, and what confirming will cost. A plain value: copying it does not
// copy or share any state inside the service.
struct Hold {
    HoldId id;
    ShowId show;
    std::vector<SeatId> seats;
    TimePoint expires_at;
    Cents amount = 0;
    friend bool operator==(const Hold&, const Hold&) = default;
};

// What a customer gets back from a successful confirm.
struct Booking {
    std::uint64_t number = 0;  // 1, 2, 3, ... within one show
    ShowId show;
    HoldId hold;
    std::vector<SeatId> seats;
    Cents amount = 0;
    std::string payment_reference;
    friend bool operator==(const Booking&, const Booking&) = default;
};
// [/snippet:values]

// [snippet:group-request]
// Step 2: a group asks for a number of seats rather than naming them, and
// may ask for them side by side in one row. The service picks the seats by
// a fixed rule (see Show::hold_group), so the same request on the same
// seat map always gets the same seats.
struct GroupRequest {
    int size = 1;
    bool adjacent = false;
};
// [/snippet:group-request]

// [snippet:errors]
// Why a hold was refused.
enum class HoldError {
    unknown_show,
    no_seats,        // the request named no seats
    unknown_seat,    // a seat that is not in this show
    duplicate_seat,  // the same seat twice in one request
    seat_held,       // someone else holds one of the seats
    seat_booked,     // one of the seats is already sold
    // Step 2, group holds:
    invalid_group_size,     // a group of fewer than one seat
    group_wider_than_row,   // an adjacent group larger than a whole row
    not_enough_seats,       // fewer free seats in the show than the group needs
    no_adjacent_block,      // no row has that many free seats side by side
};

// Why a confirm did not produce a booking.
enum class ConfirmError {
    unknown_show,
    unknown_hold,
    hold_expired,              // the hold ran out before confirm was called
    hold_released,             // released by the customer or by a failed payment
    already_confirmed,         // a different request id already confirmed this hold
    payment_in_progress,       // another request id is paying for this hold now
    request_reused,            // this request id was already used for a different hold
    payment_declined,          // the gateway said no; the seats were released
    hold_lost_during_payment,  // paid, but the hold expired or was released
                               // while the payment was in flight; refunded
};
// [/snippet:errors]

inline std::string_view to_string(HoldError error) {
    switch (error) {
        case HoldError::unknown_show: return "unknown show";
        case HoldError::no_seats: return "no seats asked for";
        case HoldError::unknown_seat: return "no such seat";
        case HoldError::duplicate_seat: return "a seat is listed twice";
        case HoldError::seat_held: return "a seat is held by someone else";
        case HoldError::seat_booked: return "a seat is already booked";
        case HoldError::invalid_group_size: return "a group needs at least one seat";
        case HoldError::group_wider_than_row: return "the group is wider than a row";
        case HoldError::not_enough_seats: return "not enough free seats";
        case HoldError::no_adjacent_block: return "no row has that many free seats together";
    }
    return "?";
}

inline std::string_view to_string(ConfirmError error) {
    switch (error) {
        case ConfirmError::unknown_show: return "unknown show";
        case ConfirmError::unknown_hold: return "no such hold";
        case ConfirmError::hold_expired: return "the hold has expired";
        case ConfirmError::hold_released: return "the hold was released";
        case ConfirmError::already_confirmed: return "the hold is already confirmed";
        case ConfirmError::payment_in_progress: return "a payment for this hold is in progress";
        case ConfirmError::request_reused: return "this request id belongs to another hold";
        case ConfirmError::payment_declined: return "the payment was declined";
        case ConfirmError::hold_lost_during_payment:
            return "the hold ran out during payment; the payment was refunded";
    }
    return "?";
}

using HoldResult = Expected<Hold, HoldError>;
using ConfirmResult = Expected<Booking, ConfirmError>;

}  // namespace tickets
