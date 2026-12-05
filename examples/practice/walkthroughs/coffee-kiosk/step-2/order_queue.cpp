#include "order_queue.hpp"

#include <string>
#include <utility>

namespace kiosk {

std::string_view to_string(Status status) {
    switch (status) {
        case Status::placed: return "placed";
        case Status::preparing: return "preparing";
        case Status::ready: return "ready";
        case Status::collected: return "collected";
    }
    return "?";  // not reached
}

namespace {

// The one status an order may move to next, or nothing once it is
// collected. The whole transition rule lives here, so "can it skip
// preparing?" has one answer in one place.
std::optional<Status> next_after(Status status) {
    switch (status) {
        case Status::placed: return Status::preparing;
        case Status::preparing: return Status::ready;
        case Status::ready: return Status::collected;
        case Status::collected: return std::nullopt;
    }
    return std::nullopt;  // not reached
}

}  // namespace

OrderQueue::OrderQueue(const Clock& clock, Promotions promotions)
    : clock_(clock), promotions_(std::move(promotions)) {}

Quote OrderQueue::preview(const Order& order) const {
    return quote(order, promotions_, clock_.now());
}

// [snippet:queue-place]
PlaceResult OrderQueue::place(Order order) {
    if (order.empty()) return Rejection{Problem::empty_order, "add a drink first"};
    // One reading of the clock, used for both the time stamp and the price,
    // so the two always agree.
    const TimeOfDay now = clock_.now();
    Quote price = quote(order, promotions_, now);
    const OrderNumber number = next_number_++;  // use this number, then move the counter on
    orders_.emplace(number,
                    PlacedOrder{number, std::move(order), Status::placed, now, std::move(price)});
    return number;
}
// [/snippet:queue-place]

// [snippet:queue-advance]
std::optional<Rejection> OrderQueue::advance(OrderNumber number, Status to) {
    const auto found = orders_.find(number);
    if (found == orders_.end()) {
        return Rejection{Problem::unknown_order, "no order " + std::to_string(number)};
    }
    PlacedOrder& placed = found->second;  // a reference: the change below is to the stored order
    if (next_after(placed.status) != to) {
        // An empty optional never equals a value, so for a collected order
        // the != is true and the move is refused here too.
        return Rejection{Problem::step_not_allowed,
                         "order " + std::to_string(number) + " is " +
                             std::string(to_string(placed.status)) + ", cannot become " +
                             std::string(to_string(to))};
    }
    placed.status = to;
    return std::nullopt;
}
// [/snippet:queue-advance]

const PlacedOrder* OrderQueue::find(OrderNumber number) const {
    const auto found = orders_.find(number);
    return found == orders_.end() ? nullptr : &found->second;
}

std::vector<OrderNumber> OrderQueue::numbers_in(Status status) const {
    std::vector<OrderNumber> numbers;
    for (const auto& [number, placed] : orders_) {
        if (placed.status == status) numbers.push_back(number);
    }
    return numbers;
}

}  // namespace kiosk
