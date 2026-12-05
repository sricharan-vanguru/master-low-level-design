#include "inventory.hpp"

#include <cstdint>
#include <limits>
#include <utility>

namespace inventory {

namespace {

std::string describe(const ProductId& product, const WarehouseId& warehouse) {
    return product.value() + " in " + warehouse.value();
}

std::string name_of(const ReservationId& id) {
    return "reservation " + std::to_string(id.value());
}

}  // namespace

Inventory::Inventory(AlertHandler on_low_stock) : on_low_stock_(std::move(on_low_stock)) {}

Result<ProductId> Inventory::add_product(ProductId id, std::string name, int low_stock_threshold) {
    if (low_stock_threshold < 0) {
        return Refusal{Reason::bad_threshold, "a threshold cannot be negative"};
    }
    const std::lock_guard lock(mutex_);
    // try_emplace adds the product only if the id is new; `inserted` says
    // whether it did, and `where` points at the entry either way.
    const auto [where, inserted] =
        products_.try_emplace(id, Product{std::move(name), low_stock_threshold, {}});
    if (!inserted) return Refusal{Reason::already_exists, "product " + id.value() + " exists"};
    return where->first;
}

Result<WarehouseId> Inventory::add_warehouse(WarehouseId id) {
    const std::lock_guard lock(mutex_);
    // insert returns {iterator, bool}; the bool is false if the id was there.
    if (!warehouses_.insert(id).second) {
        return Refusal{Reason::already_exists, "warehouse " + id.value() + " exists"};
    }
    return id;
}

// [snippet:receive]
Result<StockLevel> Inventory::receive(const ProductId& product, const WarehouseId& warehouse,
                                      int quantity) {
    const std::lock_guard lock(mutex_);
    const auto found = products_.find(product);
    if (found == products_.end()) {
        return Refusal{Reason::unknown_product, "no product " + product.value()};
    }
    if (!warehouses_.contains(warehouse)) {
        return Refusal{Reason::unknown_warehouse, "no warehouse " + warehouse.value()};
    }
    if (quantity <= 0) return Refusal{Reason::bad_quantity, "receive a positive quantity"};

    const StockLevel* current = find_level(product, warehouse);
    const int on_hand = current != nullptr ? current->on_hand : 0;
    // Written as a subtraction because on_hand + quantity could itself
    // overflow, and signed overflow is undefined behaviour.
    if (quantity > std::numeric_limits<int>::max() - on_hand) {
        return Refusal{Reason::would_overflow, "too much " + describe(product, warehouse)};
    }
    // operator[] creates a zero level the first time this pair gets stock.
    // That may throw (it allocates), but nothing has changed yet.
    StockLevel& level = found->second.stock[warehouse];
    level.on_hand += quantity;
    // Receiving raises available, so it can never cross below a threshold.
    return level;
}
// [/snippet:receive]

// [snippet:reserve]
Result<ReservationId> Inventory::reserve(const std::vector<OrderLine>& lines) {
    std::vector<LowStockAlert> alerts;
    // reserve_locked takes the lock and releases it when it returns, so the
    // alerts below are delivered with no lock held.
    Result<ReservationId> result = reserve_locked(lines, alerts);
    deliver(alerts);
    return result;
}

// Three phases. Check: refuse without changing anything. Prepare: do all the
// work that needs memory (and so may throw std::bad_alloc). Apply: change the
// counts, which cannot throw. So the order is reserved in full or not at all,
// even if memory runs out.
Result<ReservationId> Inventory::reserve_locked(const std::vector<OrderLine>& lines,
                                                std::vector<LowStockAlert>& alerts) {
    if (lines.empty()) return Refusal{Reason::empty_order, "an order needs at least one line"};
    const std::lock_guard lock(mutex_);

    // 1. Check every line. Lines for the same product and warehouse are
    //    added together, because they draw on the same count.
    std::map<std::pair<ProductId, WarehouseId>, int> wanted;
    for (const OrderLine& line : lines) {
        if (!products_.contains(line.product)) {
            return Refusal{Reason::unknown_product, "no product " + line.product.value()};
        }
        if (!warehouses_.contains(line.warehouse)) {
            return Refusal{Reason::unknown_warehouse, "no warehouse " + line.warehouse.value()};
        }
        if (line.quantity <= 0) return Refusal{Reason::bad_quantity, "order a positive quantity"};
        const StockLevel* level = find_level(line.product, line.warehouse);
        const int available = level != nullptr ? level->available() : 0;
        // operator[] starts the total at 0 the first time a pair appears.
        int& total = wanted[{line.product, line.warehouse}];
        // Not "total + quantity > available": total never exceeds available,
        // so this subtraction cannot overflow, while that sum could.
        if (line.quantity > available - total) {
            return Refusal{Reason::not_enough_available,
                           describe(line.product, line.warehouse) + ": only " +
                               std::to_string(available) + " available"};
        }
        total += line.quantity;
    }

    // 2. Prepare: build the reservation, find each count, and decide the
    //    alerts, all before the first count changes.
    struct Change {
        StockLevel* level;
        int quantity;
    };
    std::vector<Change> changes;
    changes.reserve(wanted.size());
    Reservation reservation{ReservationId{next_reservation_}, {}, ReservationState::held};
    reservation.lines.reserve(wanted.size());
    // Structured bindings: `key` is the {product, warehouse} pair, split
    // again into its two halves on the next line.
    for (const auto& [key, quantity] : wanted) {
        const auto& [product, warehouse] = key;
        reservation.lines.push_back(OrderLine{product, warehouse, quantity});
        // Not null: quantity > 0 passed the check, so available was above 0,
        // so this pair has received stock.
        StockLevel* level = find_level(product, warehouse);
        changes.push_back(Change{level, quantity});
        // Alert once per crossing: when available goes from at or above the
        // threshold to below it. Further drops while already below do not
        // alert again; once stock rises back to the threshold (a release or
        // a delivery), the next drop alerts again. No flag is needed: the
        // check told us the count before and after, under the same lock.
        const int threshold = products_.find(product)->second.threshold;
        const int before = level->available();
        const int after = before - quantity;
        if (before >= threshold && after < threshold) {
            alerts.push_back(LowStockAlert{product, warehouse, after, threshold});
        }
    }
    const ReservationId id = reservation.id;
    reservations_.emplace(id, std::move(reservation));  // may throw; nothing changed yet

    // 3. Apply. Nothing from here on allocates or throws.
    ++next_reservation_;
    for (const Change& change : changes) change.level->reserved += change.quantity;
    return id;
}
// [/snippet:reserve]

Result<ReservationState> Inventory::commit(const ReservationId& id) {
    return finish(id, ReservationState::committed);
}

Result<ReservationState> Inventory::release(const ReservationId& id) {
    return finish(id, ReservationState::released);
}

// [snippet:finish]
// Commit and release differ only in the target state and in whether on hand
// falls too. Neither can cause an alert: commit lowers on hand and reserved
// by the same amount, so available stays the same, and release raises it.
Result<ReservationState> Inventory::finish(const ReservationId& id, ReservationState target) {
    const std::lock_guard lock(mutex_);
    const auto found = reservations_.find(id);
    if (found == reservations_.end()) {
        return Refusal{Reason::unknown_reservation, "no " + name_of(id)};
    }
    Reservation& reservation = found->second;
    switch (classify(reservation.state, target)) {
        case Move::repeat:
            return reservation.state;  // done before: succeed, change nothing
        case Move::illegal:
            if (reservation.state == ReservationState::committed) {
                return Refusal{Reason::already_committed, name_of(id) + " has shipped"};
            }
            return Refusal{Reason::already_released, name_of(id) + " was released"};
        case Move::apply:
            break;
    }
    // The reservation is held, so each of its lines is still counted in the
    // reserved of a level that exists. The subtractions therefore keep
    // 0 <= reserved <= on_hand. Nothing here allocates or throws.
    for (const OrderLine& line : reservation.lines) {
        StockLevel* level = find_level(line.product, line.warehouse);
        level->reserved -= line.quantity;
        if (target == ReservationState::committed) level->on_hand -= line.quantity;
    }
    reservation.state = target;
    return target;
}
// [/snippet:finish]

StockLevel Inventory::level(const ProductId& product, const WarehouseId& warehouse) const {
    const std::lock_guard lock(mutex_);
    const StockLevel* found = find_level(product, warehouse);
    return found != nullptr ? *found : StockLevel{};
}

std::optional<Reservation> Inventory::reservation(const ReservationId& id) const {
    const std::lock_guard lock(mutex_);
    const auto found = reservations_.find(id);
    if (found == reservations_.end()) return std::nullopt;
    return found->second;
}

bool Inventory::invariants_hold() const {
    const std::lock_guard lock(mutex_);
    // What the held reservations have set aside, per product and warehouse.
    // A 64-bit total, so adding up many lines cannot overflow.
    std::map<std::pair<ProductId, WarehouseId>, std::int64_t> held;
    for (const auto& [id, reservation] : reservations_) {
        if (reservation.state != ReservationState::held) continue;
        for (const OrderLine& line : reservation.lines) {
            if (line.quantity <= 0) return false;
            held[{line.product, line.warehouse}] += line.quantity;
        }
    }
    std::size_t matched = 0;
    for (const auto& [product_id, product] : products_) {
        for (const auto& [warehouse_id, level] : product.stock) {
            if (level.on_hand < 0 || level.reserved < 0 || level.reserved > level.on_hand) {
                return false;
            }
            const auto found = held.find({product_id, warehouse_id});
            const std::int64_t expected = found != held.end() ? found->second : 0;
            if (found != held.end()) ++matched;
            if (level.reserved != expected) return false;
        }
    }
    return matched == held.size();  // no held line points at missing stock
}

StockLevel* Inventory::find_level(const ProductId& product, const WarehouseId& warehouse) {
    const auto found = products_.find(product);
    if (found == products_.end()) return nullptr;
    const auto level = found->second.stock.find(warehouse);
    return level != found->second.stock.end() ? &level->second : nullptr;
}

const StockLevel* Inventory::find_level(const ProductId& product,
                                        const WarehouseId& warehouse) const {
    const auto found = products_.find(product);
    if (found == products_.end()) return nullptr;
    const auto level = found->second.stock.find(warehouse);
    return level != found->second.stock.end() ? &level->second : nullptr;
}

// [snippet:deliver]
// Runs with no lock held, on the thread that made the change. noexcept: if
// the handler throws, the program stops (std::terminate) rather than lose a
// change the caller has not yet been told about.
void Inventory::deliver(const std::vector<LowStockAlert>& alerts) const noexcept {
    if (!on_low_stock_) return;  // no handler was given
    for (const LowStockAlert& alert : alerts) on_low_stock_(alert);
}
// [/snippet:deliver]

}  // namespace inventory
