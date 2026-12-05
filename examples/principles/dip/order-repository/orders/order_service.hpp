#pragma once

#include <string>
#include <vector>

#include "order.hpp"
#include "order_repository.hpp"

// [snippet:service]
// The business rules for orders. It knows nothing about how orders are
// stored: no keys, no text format, no database client.
class OrderService final {
public:
    // The repository is not owned and must outlive the service.
    // It can be any class that implements OrderRepository: the database
    // adapter in main, or an in-memory fake in the tests.
    explicit OrderService(OrderRepository& repository);

    // Throws std::invalid_argument for an empty customer, no lines, or a
    // line with an empty SKU or a quantity or price below 1.
    int place(std::string customer, std::vector<OrderLine> lines);
    // Throws std::logic_error if the order has shipped.
    void cancel(int id);
    // Throws std::logic_error if the order was cancelled.
    void ship(int id);
    // All three throw std::out_of_range for an unknown id.
    // get returns a copy of the stored order.
    Order get(int id) const;

private:
    OrderRepository& repository_;  // the interface, not the database
};
// [/snippet:service]
