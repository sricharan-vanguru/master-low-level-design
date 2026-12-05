#pragma once

#include <map>
#include <optional>
#include <string_view>
#include <variant>
#include <vector>

#include "clock.hpp"
#include "order.hpp"
#include "promotion.hpp"
#include "rejection.hpp"

namespace kiosk {

// [snippet:queue]
// Where a placed order is. It only ever moves forward, one step at a time:
// placed -> preparing -> ready -> collected.
enum class Status { placed, preparing, ready, collected };

[[nodiscard]] std::string_view to_string(Status status);

// The number printed on the receipt and called out at the counter.
using OrderNumber = int;

// An order the queue has accepted, with its number and where it is now.
// Step 2 adds when it was placed and what it cost then: the price is fixed
// at that moment, so a promotion ending while the drinks are made does not
// change what the customer already paid.
struct PlacedOrder {
    OrderNumber number = 0;
    Order order;
    Status status = Status::placed;
    TimeOfDay placed_at;
    Quote quote;
};

// Either the number the new order was given or why it was refused.
using PlaceResult = std::variant<OrderNumber, Rejection>;

// The orders waiting for, being made by, or ready from the bar. In memory
// only: if the kiosk restarts, the queue is lost (the shop said that is
// acceptable for now). Single-threaded: one kiosk and one bar screen
// calling from the same thread.
class OrderQueue {
public:
    // The queue keeps a reference to the clock, not a copy: the clock must
    // outlive the queue (in the tests and the demo, both are locals and the
    // clock is declared first, so it is destroyed last). The promotions are
    // taken by value and owned.
    OrderQueue(const Clock& clock, Promotions promotions);

    // What the order would cost if placed now, for the kiosk screen to
    // show. It is not a promise: place() prices the order again.
    [[nodiscard]] Quote preview(const Order& order) const;

    // Takes the order by value, so the queue owns its own copy (pass
    // std::move(order) to hand it over without copying). Refuses an empty
    // order with empty_order. Numbers start at 1 and go up by one for each
    // order accepted; a refused order does not use up a number. Reads the
    // clock once and prices the order at that time with quote().
    PlaceResult place(Order order);

    // Moves the order to `to`, which must be the status straight after its
    // current one. Refuses an unknown number (unknown_order) and any other
    // move (step_not_allowed): skipping a step, going back, staying put,
    // or moving a collected order. A refusal changes nothing.
    std::optional<Rejection> advance(OrderNumber number, Status to);

    // The order with this number, or nullptr. Map entries never move and
    // the queue never erases one, so the pointer stays valid as long as
    // this queue does (the clock reference means it cannot be assigned).
    [[nodiscard]] const PlacedOrder* find(OrderNumber number) const;

    // The numbers of the orders in a status, oldest first: what the bar
    // screen shows under "to make" and the counter screen under "ready".
    [[nodiscard]] std::vector<OrderNumber> numbers_in(Status status) const;

private:
    // Keyed by number. Numbers only go up, so the map's order (smallest key
    // first) is also the order the orders were placed in.
    std::map<OrderNumber, PlacedOrder> orders_;
    const Clock& clock_;
    Promotions promotions_;
    OrderNumber next_number_ = 1;
};
// [/snippet:queue]

}  // namespace kiosk
