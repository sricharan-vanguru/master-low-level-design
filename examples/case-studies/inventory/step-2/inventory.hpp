#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "clock.hpp"
#include "ids.hpp"
#include "reservation.hpp"
#include "result.hpp"

namespace inventory {

// [snippet:batch]
// One delivery of a product, kept together because it shares an expiry date.
// The stock of a product in a warehouse is now a list of batches rather than
// one pair of counts. Each batch keeps 0 <= reserved <= on_hand, as the
// whole count did in step 1, and a batch whose on hand reaches 0 is removed.
struct Batch {
    BatchId id;
    Date expires_on;  // expired from the first moment of this day
    int on_hand = 0;
    int reserved = 0;

    [[nodiscard]] int unreserved() const { return on_hand - reserved; }
    [[nodiscard]] bool expired(TimePoint now) const { return now >= expires_on; }
};

// True if `a` should be used before `b`: it expires sooner, or on the same
// day but arrived earlier (a lower id). Batches are kept sorted this way, so
// walking a list from the front is "first expiry, first out" (FEFO), and the
// tie-break makes the choice the same on every run.
[[nodiscard]] inline bool sooner(const Batch& a, const Batch& b) {
    if (a.expires_on != b.expires_on) return a.expires_on < b.expires_on;
    return a.id < b.id;
}

// The stock of one product in one warehouse, added up over its batches.
//   on_hand   units on the shelf, expired or not
//   reserved  units that held reservations have set aside
//   expired   units in expired batches that nobody has reserved: on the
//             shelf, but no order may take them
//   available what a new order may take: on hand - reserved - expired
struct StockLevel {
    int on_hand = 0;
    int reserved = 0;
    int expired = 0;
    [[nodiscard]] int available() const { return on_hand - reserved - expired; }
};

// Sent when the available stock of a product in a warehouse drops below the
// product's threshold, so someone can reorder.
struct LowStockAlert {
    ProductId product;
    WarehouseId warehouse;
    int available;
    int threshold;
};

// One line of the expiry report: a batch past its date that is still on the
// shelf. Removing it (a write-off) is a person's decision, left out here.
struct ExpiredBatch {
    ProductId product;
    WarehouseId warehouse;
    BatchId batch;
    Date expires_on;
    int on_hand;
    int reserved;  // held reservations on it can be released, not committed
};

// What one transfer moved: this many units of this batch, keeping its date.
struct BatchMove {
    BatchId batch;
    Date expires_on;
    int quantity;
};
// [/snippet:batch]

// [snippet:inventory-class]
// Products, warehouses, the batches of each product in each warehouse, and
// the reservations against them.
//
// Every public member function may be called from many threads at once. One
// mutex still guards all the data. A transfer touches two warehouses; with a
// lock per warehouse, a transfer from A to B and one from B to A could each
// take its first lock and wait forever for the other's (a deadlock) unless
// both took the locks in one fixed order. With one lock there is no order to
// get wrong, and a transfer is atomic from the outside: no caller can see the
// stock in both warehouses or in neither.
//
// Low-stock alerts are collected while the lock is held and delivered after
// it is released, on the thread that made the change. So the handler may
// call back into the inventory. It must be safe to call from several threads
// at once and must not throw (delivery is noexcept).
//
// The clock is not owned: it must outlive the inventory.
class Inventory {
public:
    using AlertHandler = std::function<void(const LowStockAlert&)>;

    explicit Inventory(const Clock& clock, AlertHandler on_low_stock = {});

    Inventory(const Inventory&) = delete;
    Inventory& operator=(const Inventory&) = delete;

    // Refuses an id already in use, and a negative threshold. A threshold of
    // 0 means "never alert".
    Result<ProductId> add_product(ProductId id, std::string name, int low_stock_threshold);
    Result<WarehouseId> add_warehouse(WarehouseId id);

    // A delivery arrives as a new batch. Refuses stock already past its date.
    Result<BatchId> receive(const ProductId& product, const WarehouseId& warehouse, int quantity,
                            Date expires_on);

    // Sets stock aside for every line of an order, or for none of them,
    // taking unexpired batches earliest expiry first.
    Result<ReservationId> reserve(const std::vector<OrderLine>& lines);
    // The order shipped. Refused (batch_expired), changing nothing, if any
    // batch it holds has expired since: release it and reserve again.
    Result<ReservationState> commit(const ReservationId& id);
    // The order was cancelled. Allowed even if a batch has expired.
    Result<ReservationState> release(const ReservationId& id);

    // Moves unreserved, unexpired stock of a product from one warehouse to
    // another, earliest expiry first, all of it or none. Each batch keeps its
    // id and date; if the destination already has that batch (stock moving
    // back), it is topped up. The move is instant: a truck journey with an
    // "in transit" state is out of scope.
    Result<std::vector<BatchMove>> transfer(const ProductId& product, const WarehouseId& from,
                                            const WarehouseId& to, int quantity);

    // Lists every expired batch still on hand, and sends any low-stock alert
    // that expiry alone caused (time passing changes no count, so otherwise
    // nothing would notice until the next drop). Meant to run daily, say.
    std::vector<ExpiredBatch> review_expiry();

    [[nodiscard]] StockLevel level(const ProductId& product, const WarehouseId& warehouse) const;
    // Copies, so the caller never holds a reference into locked data.
    [[nodiscard]] std::vector<Batch> batches(const ProductId& product,
                                             const WarehouseId& warehouse) const;
    [[nodiscard]] std::optional<Reservation> reservation(const ReservationId& id) const;
    // On hand in every warehouse together. 64-bit: many full warehouses
    // could add up to more than an int holds.
    [[nodiscard]] std::int64_t total_on_hand(const ProductId& product) const;

    // For tests: every batch has 0 <= reserved <= on_hand and on_hand > 0;
    // batches are in FEFO order with no id twice; a batch id has one date in
    // every warehouse; no warehouse count exceeds an int; each batch's
    // reserved equals the held allocations on it.
    [[nodiscard]] bool invariants_hold() const;

private:
    // The stock of one product in one warehouse.
    struct Cell {
        std::vector<Batch> batches;  // kept sorted by sooner()
        // Whether available was below the threshold when last looked at. A
        // drop alerts only if this was false: once per crossing. Step 1 did
        // not need it, because every change saw the count before and after.
        // Now time can lower available (a batch expires) with no operation
        // to see it, so the inventory must remember what it last saw.
        bool low = true;  // a new cell is empty: count it as already low
    };
    struct Product {
        std::string name;
        int threshold;
        std::map<WarehouseId, Cell> stock;  // an entry appears with the first stock
    };

    // The halves of the public functions that can alert, run under the lock.
    // (receive, commit, and release never alert, so they lock directly.)
    Result<ReservationId> reserve_locked(const std::vector<OrderLine>& lines,
                                         std::vector<LowStockAlert>& alerts);
    Result<std::vector<BatchMove>> transfer_locked(const ProductId& product,
                                                   const WarehouseId& from, const WarehouseId& to,
                                                   int quantity,
                                                   std::vector<LowStockAlert>& alerts);
    std::vector<ExpiredBatch> review_locked(std::vector<LowStockAlert>& alerts);
    // Commit and release: they differ only in the target state.
    Result<ReservationState> finish(const ReservationId& id, ReservationState target);

    // nullptr if the pair has never received stock. No id is copied, so
    // these cannot throw.
    [[nodiscard]] Cell* find_cell(const ProductId& product, const WarehouseId& warehouse);
    [[nodiscard]] const Cell* find_cell(const ProductId& product,
                                        const WarehouseId& warehouse) const;
    [[nodiscard]] int threshold_of(const ProductId& product) const;

    // Before a change that lowers available: decide the cell's new low flag
    // and add an alert if it crosses below. The caller stores the flag once
    // the change is applied.
    [[nodiscard]] bool plan_low(const ProductId& product, const WarehouseId& warehouse,
                                const Cell& cell, int available_after,
                                std::vector<LowStockAlert>& alerts) const;
    // After a change that raises available: if it is back at or above the
    // threshold, clear the flag, so the next drop alerts again.
    void rearm(const ProductId& product, Cell& cell, TimePoint now) const;

    void deliver(const std::vector<LowStockAlert>& alerts) const noexcept;

    const Clock& clock_;
    const AlertHandler on_low_stock_;  // never changed, so safe to read unlocked

    mutable std::mutex mutex_;  // guards everything below
    std::map<ProductId, Product> products_;
    std::set<WarehouseId> warehouses_;
    std::map<ReservationId, Reservation> reservations_;
    std::uint64_t next_reservation_ = 1;
    std::uint64_t next_batch_ = 1;
};
// [/snippet:inventory-class]

}  // namespace inventory
