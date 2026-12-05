#pragma once

#include <optional>

#include "order.hpp"

// [snippet:repository]
// Owned by the orders module and written in its terms: orders and ids,
// not keys, rows, or files. Storage adapters implement it.
// An interface (an abstract class): apart from the destructor, only pure
// virtual functions, `= 0`, which each storage adapter must write.
// OrderService calls these through an OrderRepository&, so it never
// learns which adapter it is talking to.
class OrderRepository {
public:
    // Virtual, so destroying an adapter through this base type is safe.
    virtual ~OrderRepository() = default;

    // Returns an id that no order has used yet.
    virtual int next_id() = 0;
    // Stores the order, replacing any stored order with the same id.
    virtual void save(const Order& order) = 0;
    // The stored order, or an empty optional (std::nullopt) if there is
    // none with this id. "Not found" is an ordinary answer, not an error.
    virtual std::optional<Order> find(int id) const = 0;

protected:
    // Protected, so code outside the family cannot copy or assign through
    // OrderRepository references, which would copy only the base part
    // (slicing); see the idiom reference, "Interfaces".
    OrderRepository() = default;
    OrderRepository(const OrderRepository&) = default;
    OrderRepository& operator=(const OrderRepository&) = default;
};
// [/snippet:repository]
