#include "order_status.hpp"

#include <stdexcept>
#include <utility>

std::string_view name(OrderStatus status) {
    switch (status) {
    case OrderStatus::placed:
        return "placed";
    case OrderStatus::paid:
        return "paid";
    case OrderStatus::shipped:
        return "shipped";
    case OrderStatus::delivered:
        return "delivered";
    case OrderStatus::cancelled:
        return "cancelled";
    }
    throw std::invalid_argument{"name: not an order status"};
}

std::string_view name(OrderEvent event) {
    switch (event) {
    case OrderEvent::pay:
        return "pay";
    case OrderEvent::ship:
        return "ship";
    case OrderEvent::deliver:
        return "deliver";
    case OrderEvent::cancel:
        return "cancel";
    }
    throw std::invalid_argument{"name: not an order event"};
}

// [snippet:status-impl]
// Every rule of the order's life in one function. In: the current status
// and an event. Out: the next status, or std::nullopt ("no value") when
// the event is not allowed now. Nothing is changed: the caller decides
// what to do with the answer.
// The switch picks the case for the current status; inside it, each `if`
// tests one allowed event and returns at once. Reaching the end of a case
// means no allowed event matched, so it returns std::nullopt.
std::optional<OrderStatus> after(OrderStatus status, OrderEvent event) {
    switch (status) {
    case OrderStatus::placed:
        // Returning a plain OrderStatus fills the optional with it.
        if (event == OrderEvent::pay) {
            return OrderStatus::paid;
        }
        if (event == OrderEvent::cancel) {
            return OrderStatus::cancelled;
        }
        return std::nullopt;
    case OrderStatus::paid:
        if (event == OrderEvent::ship) {
            return OrderStatus::shipped;
        }
        if (event == OrderEvent::cancel) {
            return OrderStatus::cancelled;  // the payment is refunded
        }
        return std::nullopt;
    case OrderStatus::shipped:
        if (event == OrderEvent::deliver) {
            return OrderStatus::delivered;
        }
        return std::nullopt;
    // Two case labels in a row share one body.
    case OrderStatus::delivered:
    case OrderStatus::cancelled:
        return std::nullopt;  // final: nothing more can happen
    }
    // Every case above returns, so this line runs only for a value that is
    // not one of the five statuses (for example, a bad static_cast from an
    // int). Without it, the function could end without returning anything.
    throw std::invalid_argument{"after: not an order status"};
}
// [/snippet:status-impl]

namespace pattern {

std::unique_ptr<OrderState> Placed::on(OrderEvent event) const {
    if (event == OrderEvent::pay) {
        return std::make_unique<Paid>();
    }
    if (event == OrderEvent::cancel) {
        return std::make_unique<Cancelled>();
    }
    return nullptr;
}

std::unique_ptr<OrderState> Paid::on(OrderEvent event) const {
    if (event == OrderEvent::ship) {
        return std::make_unique<Shipped>();
    }
    if (event == OrderEvent::cancel) {
        return std::make_unique<Cancelled>();
    }
    return nullptr;
}

std::unique_ptr<OrderState> Shipped::on(OrderEvent event) const {
    if (event == OrderEvent::deliver) {
        return std::make_unique<Delivered>();
    }
    return nullptr;
}

Order::Order() : state_{std::make_unique<Placed>()} {}

bool Order::handle(OrderEvent event) {
    std::unique_ptr<OrderState> next = state_->on(event);
    if (!next) {
        return false;
    }
    state_ = std::move(next);
    return true;
}

OrderStatus Order::status() const { return state_->status(); }

}  // namespace pattern
