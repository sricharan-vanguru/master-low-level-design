#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "ids.hpp"
#include "reservation.hpp"
#include "result.hpp"

namespace inventory {

// [snippet:stock-level]
// The stock of one product in one warehouse.
//   on_hand   units physically on the shelf
//   reserved  units on the shelf that held reservations have set aside
//   available what a new order may still take: on hand minus reserved
// The inventory keeps 0 <= reserved <= on_hand at all times, so available is
// never negative either.
struct StockLevel {
    int on_hand = 0;
    int reserved = 0;
    [[nodiscard]] int available() const { return on_hand - reserved; }
};

// Sent when the available stock of a product in a warehouse drops below the
// product's threshold, so someone can reorder.
struct LowStockAlert {
    ProductId product;
    WarehouseId warehouse;
    int available;
    int threshold;
};
// [/snippet:stock-level]

// [snippet:inventory-class]
// Products, warehouses, the stock of each product in each warehouse, and the
// reservations against that stock.
//
// Every public member function may be called from many threads at once. One
// mutex guards all the data. A reservation can touch several products and
// warehouses, and must take all of them or none; with one lock that is
// simply "check everything, then change everything" while holding it. Locks
// per product would let unrelated orders run in parallel, but a multi-line
// order would then need several locks taken in a fixed order to avoid
// deadlock, which is more to get right than this design needs.
//
// Low-stock alerts are collected while the lock is held and delivered after
// it is released, on the thread that made the change. So the handler may
// call back into the inventory, and a slow handler does not hold up other
// orders. The handler must be safe to call from several threads at once and
// must not throw (delivery is noexcept: by then the stock has changed and
// the caller must still get its result).
class Inventory {
public:
    using AlertHandler = std::function<void(const LowStockAlert&)>;

    explicit Inventory(AlertHandler on_low_stock = {});

    // The mutex cannot be copied or moved, and neither can an inventory.
    Inventory(const Inventory&) = delete;
    Inventory& operator=(const Inventory&) = delete;

    // Refuses an id already in use, and a negative threshold. A threshold of
    // 0 means "never alert" (available cannot drop below 0).
    Result<ProductId> add_product(ProductId id, std::string name, int low_stock_threshold);
    Result<WarehouseId> add_warehouse(WarehouseId id);

    // Stock arrives: on hand goes up. Returns the new level.
    Result<StockLevel> receive(const ProductId& product, const WarehouseId& warehouse,
                               int quantity);

    // Sets stock aside for every line of an order, or for none of them.
    Result<ReservationId> reserve(const std::vector<OrderLine>& lines);
    // The order shipped: on hand and reserved both fall by each line.
    // Repeating it is a success that changes nothing.
    Result<ReservationState> commit(const ReservationId& id);
    // The order was cancelled: reserved falls, so available rises.
    // Repeating it is a success that changes nothing.
    Result<ReservationState> release(const ReservationId& id);

    // Zero on hand and zero reserved for a pair that never received stock.
    [[nodiscard]] StockLevel level(const ProductId& product, const WarehouseId& warehouse) const;
    // A copy, so the caller never holds a reference into locked data.
    [[nodiscard]] std::optional<Reservation> reservation(const ReservationId& id) const;

    // For tests: no count is negative, reserved never exceeds on hand, and
    // each count's reserved equals the sum of the held reservations on it.
    [[nodiscard]] bool invariants_hold() const;

private:
    struct Product {
        std::string name;
        int threshold;
        // Stock per warehouse. An entry appears the first time stock arrives.
        std::map<WarehouseId, StockLevel> stock;
    };

    // The parts of reserve, commit, and release that run under the lock.
    Result<ReservationId> reserve_locked(const std::vector<OrderLine>& lines,
                                         std::vector<LowStockAlert>& alerts);
    Result<ReservationState> finish(const ReservationId& id, ReservationState target);

    // nullptr if the pair has never received stock. Lookups by reference:
    // they copy no id, so they cannot throw.
    [[nodiscard]] StockLevel* find_level(const ProductId& product, const WarehouseId& warehouse);
    [[nodiscard]] const StockLevel* find_level(const ProductId& product,
                                               const WarehouseId& warehouse) const;
    void deliver(const std::vector<LowStockAlert>& alerts) const noexcept;

    // Set once by the constructor and never changed, so reading it outside
    // the lock is safe.
    const AlertHandler on_low_stock_;

    mutable std::mutex mutex_;  // guards everything below
    std::map<ProductId, Product> products_;
    std::set<WarehouseId> warehouses_;
    std::map<ReservationId, Reservation> reservations_;
    std::uint64_t next_reservation_ = 1;
};
// [/snippet:inventory-class]

}  // namespace inventory
