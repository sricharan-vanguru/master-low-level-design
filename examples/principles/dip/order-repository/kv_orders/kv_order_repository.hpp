#pragma once

#include <optional>

#include "kv_store.hpp"
#include "order_repository.hpp"

// [snippet:adapter]
// Stores orders in a kv::Store. The only code that knows both the orders
// module and the database client.
// It translates both ways: save turns an Order into a key and a text row,
// and find turns a row back into an Order. `final` means no class can
// derive from it, and each `override` asks the compiler to check that the
// function really replaces one declared in OrderRepository.
class KvOrderRepository final : public OrderRepository {
public:
    // The store is not owned and must outlive the repository.
    explicit KvOrderRepository(kv::Store& store);

    // Throws std::runtime_error if the stored counter cannot be read or
    // has reached the largest int.
    int next_id() override;
    // Throws std::invalid_argument if the customer contains a newline, or
    // a SKU is empty or contains whitespace: the row format cannot hold them.
    void save(const Order& order) override;
    // Throws std::runtime_error if the stored row cannot be read.
    // Returns an empty optional if no row is stored under the id's key.
    std::optional<Order> find(int id) const override;

private:
    kv::Store& store_;  // the database client: not owned
};
// [/snippet:adapter]
