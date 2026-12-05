#pragma once

#include <string_view>
#include <vector>

#include "ids.hpp"

namespace inventory {

// [snippet:reservation-state]
// The life of a reservation. It starts held: the stock is set aside, so no
// other order can take it, but it is still on the shelf. It then ends one of
// two ways and stays there for good:
//   held -> committed   the order shipped: the stock left the building
//   held -> released    the order was cancelled: the stock is free again
enum class ReservationState { held, committed, released };

[[nodiscard]] constexpr std::string_view to_string(ReservationState state) {
    switch (state) {
        case ReservationState::held: return "held";
        case ReservationState::committed: return "committed";
        case ReservationState::released: return "released";
    }
    return "?";  // not reached
}

// What asking a reservation to move to `to` would do.
//   apply    a legal move: change the state and the stock counts
//   repeat   it is already in `to`: change nothing and report success, so a
//            caller that retries commit or release (say, after a lost reply)
//            cannot ship or free the same stock twice
//   illegal  refuse: nothing returns to held, a shipped order cannot be
//            released, and a released order cannot be shipped
enum class Move { apply, repeat, illegal };

[[nodiscard]] constexpr Move classify(ReservationState from, ReservationState to) {
    if (to == ReservationState::held) return Move::illegal;  // never a target
    if (from == to) return Move::repeat;
    if (from == ReservationState::held) return Move::apply;
    return Move::illegal;  // committed -> released, or released -> committed
}
// [/snippet:reservation-state]

// [snippet:order-line]
// One line of an order: this many of a product, from this warehouse.
// Choosing the warehouse for the customer is out of scope; the order says.
struct OrderLine {
    ProductId product;
    WarehouseId warehouse;
    int quantity;
};

// A reservation as the inventory keeps it. `lines` holds one line per
// product and warehouse: an order that names the same pair twice is merged
// into one line with the total, so commit and release touch each count once.
struct Reservation {
    ReservationId id;
    std::vector<OrderLine> lines;
    ReservationState state;
};
// [/snippet:order-line]

}  // namespace inventory
