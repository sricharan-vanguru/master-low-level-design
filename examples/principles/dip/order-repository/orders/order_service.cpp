#include "order_service.hpp"

#include <optional>
#include <stdexcept>
#include <utility>

OrderService::OrderService(OrderRepository& repository) : repository_{repository} {}

// [snippet:service-impl]
// Checks every rule first, and only then asks the repository for an id
// and saves. A refused order therefore saves nothing and uses up no id.
// Returns the id the repository gave the new order.
int OrderService::place(std::string customer, std::vector<OrderLine> lines) {
    if (customer.empty()) {
        throw std::invalid_argument{"an order needs a customer"};
    }
    if (lines.empty()) {
        throw std::invalid_argument{"an order needs at least one line"};
    }
    for (const OrderLine& line : lines) {
        if (line.sku.empty() || line.quantity < 1 || line.unit_price_cents < 1) {
            throw std::invalid_argument{"bad order line '" + line.sku + "'"};
        }
    }
    // Build the order in member order: id, customer, lines, status.
    // std::move hands over the parameters' text and vector instead of
    // copying them; customer and lines are not used again after this.
    const Order order{repository_.next_id(), std::move(customer), std::move(lines),
                      OrderStatus::placed};
    repository_.save(order);  // how and where it is stored is the adapter's job
    return order.id;
}

// Reads like the requirement: load the order, refuse if it has shipped,
// change the status, save it back. Nothing is saved if it throws.
void OrderService::cancel(int id) {
    // A local copy; get throws std::out_of_range if there is no such order.
    Order order = get(id);
    if (order.status == OrderStatus::shipped) {
        throw std::logic_error{"order " + std::to_string(id) + " has shipped"};
    }
    order.status = OrderStatus::cancelled;  // changes only the local copy...
    repository_.save(order);  // ...so it must be saved to take effect
}
// [/snippet:service-impl]

void OrderService::ship(int id) {
    Order order = get(id);
    if (order.status == OrderStatus::cancelled) {
        throw std::logic_error{"order " + std::to_string(id) + " was cancelled"};
    }
    order.status = OrderStatus::shipped;
    repository_.save(order);
}

Order OrderService::get(int id) const {
    std::optional<Order> order = repository_.find(id);
    if (!order) {
        throw std::out_of_range{"no order " + std::to_string(id)};
    }
    return std::move(*order);
}
