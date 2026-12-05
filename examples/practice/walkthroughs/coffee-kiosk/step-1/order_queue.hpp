#pragma once

#include <map>
#include <optional>
#include <string_view>
#include <variant>
#include <vector>

#include "order.hpp"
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
struct PlacedOrder {
    OrderNumber number = 0;
    Order order;
    Status status = Status::placed;
};

// Either the number the new order was given or why it was refused.
using PlaceResult = std::variant<OrderNumber, Rejection>;

// The orders waiting for, being made by, or ready from the bar. In memory
// only: if the kiosk restarts, the queue is lost (the shop said that is
// acceptable for now). Single-threaded: one kiosk and one bar screen
// calling from the same thread.
class OrderQueue {
public:
    // Takes the order by value, so the queue owns its own copy (pass
    // std::move(order) to hand it over without copying). Refuses an empty
    // order with empty_order. Numbers start at 1 and go up by one for each
    // order accepted; a refused order does not use up a number.
    PlaceResult place(Order order);

    // Moves the order to `to`, which must be the status straight after its
    // current one. Refuses an unknown number (unknown_order) and any other
    // move (step_not_allowed): skipping a step, going back, staying put,
    // or moving a collected order. A refusal changes nothing.
    std::optional<Rejection> advance(OrderNumber number, Status to);

    // The order with this number, or nullptr. Map entries never move and
    // the queue never erases one, so the pointer stays valid as long as
    // this queue exists and is not assigned a new value.
    [[nodiscard]] const PlacedOrder* find(OrderNumber number) const;

    // The numbers of the orders in a status, oldest first: what the bar
    // screen shows under "to make" and the counter screen under "ready".
    [[nodiscard]] std::vector<OrderNumber> numbers_in(Status status) const;

private:
    // Keyed by number. Numbers only go up, so the map's order (smallest key
    // first) is also the order the orders were placed in.
    std::map<OrderNumber, PlacedOrder> orders_;
    OrderNumber next_number_ = 1;
};
// [/snippet:queue]

}  // namespace kiosk
