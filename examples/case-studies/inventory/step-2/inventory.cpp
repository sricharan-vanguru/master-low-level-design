#include "inventory.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <tuple>
#include <utility>

namespace inventory {

namespace {

std::string describe(const ProductId& product, const WarehouseId& warehouse) {
    return product.value() + " in " + warehouse.value();
}

std::string name_of(const ReservationId& id) {
    return "reservation " + std::to_string(id.value());
}

// What a new order could take from these batches at `now`: the unreserved
// units of every batch that has not expired.
int available_in(const std::vector<Batch>& batches, TimePoint now) {
    int total = 0;
    for (const Batch& batch : batches) {
        if (!batch.expired(now)) total += batch.unreserved();
    }
    return total;
}

// 64-bit so the check against the int limit cannot itself overflow.
std::int64_t on_hand_in(const std::vector<Batch>& batches) {
    std::int64_t total = 0;
    for (const Batch& batch : batches) total += batch.on_hand;
    return total;
}

Batch* find_batch(std::vector<Batch>& batches, const BatchId& id) {
    // find_if returns end() if no batch has this id.
    const auto found = std::find_if(batches.begin(), batches.end(),
                                    [&id](const Batch& batch) { return batch.id == id; });
    return found != batches.end() ? &*found : nullptr;
}

// [snippet:add-batch]
// Adds stock to a list of batches: tops up the batch with the same id if
// there is one (part of a lot coming back), or else inserts a new batch at
// its place in FEFO order. lower_bound finds the first batch that is not
// used before `incoming`, which is where it belongs.
//
// The caller must have reserved room for one more batch. Then insert never
// reallocates, and moving a Batch (plain numbers) cannot throw, so this
// cannot throw: it is safe to call after other counts have changed.
void add_batch(std::vector<Batch>& batches, const Batch& incoming) {
    if (Batch* same = find_batch(batches, incoming.id)) {
        same->on_hand += incoming.on_hand;
        return;
    }
    batches.insert(std::lower_bound(batches.begin(), batches.end(), incoming, sooner), incoming);
}
// [/snippet:add-batch]

bool is_empty(const Batch& batch) { return batch.on_hand == 0; }

}  // namespace

Inventory::Inventory(const Clock& clock, AlertHandler on_low_stock)
    : clock_(clock), on_low_stock_(std::move(on_low_stock)) {}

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
Result<BatchId> Inventory::receive(const ProductId& product, const WarehouseId& warehouse,
                                   int quantity, Date expires_on) {
    const std::lock_guard lock(mutex_);
    const auto found = products_.find(product);
    if (found == products_.end()) {
        return Refusal{Reason::unknown_product, "no product " + product.value()};
    }
    if (!warehouses_.contains(warehouse)) {
        return Refusal{Reason::unknown_warehouse, "no warehouse " + warehouse.value()};
    }
    if (quantity <= 0) return Refusal{Reason::bad_quantity, "receive a positive quantity"};
    const TimePoint now = clock_.now();
    if (now >= expires_on) {
        return Refusal{Reason::already_expired, "this stock is past its expiry date"};
    }
    const Cell* existing = find_cell(product, warehouse);
    const std::int64_t on_hand = existing != nullptr ? on_hand_in(existing->batches) : 0;
    if (quantity > std::numeric_limits<int>::max() - on_hand) {
        return Refusal{Reason::would_overflow, "too much " + describe(product, warehouse)};
    }

    // Prepare. operator[] creates an empty cell the first time; reserve makes
    // room for the new batch. Either may throw (they allocate). An empty
    // cell reads as zero stock, the same as no cell, so a throw here changes
    // nothing a caller can see.
    Cell& cell = found->second.stock[warehouse];
    cell.batches.reserve(cell.batches.size() + 1);

    // Apply. Nothing below throws.
    const BatchId id{next_batch_++};
    add_batch(cell.batches, Batch{id, expires_on, quantity, 0});
    rearm(product, cell, now);
    return id;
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

// Check, prepare, apply, as in step 1. What is new: the units come from
// batches, earliest expiry first, skipping expired ones, and the reservation
// records which batch each unit came from.
Result<ReservationId> Inventory::reserve_locked(const std::vector<OrderLine>& lines,
                                                std::vector<LowStockAlert>& alerts) {
    if (lines.empty()) return Refusal{Reason::empty_order, "an order needs at least one line"};
    const std::lock_guard lock(mutex_);
    // Read the clock once, so the whole order sees the same moment: a batch
    // cannot expire halfway through the check.
    const TimePoint now = clock_.now();

    // 1. Check every line. Lines for the same product and warehouse are
    //    added together, because they draw on the same batches.
    std::map<std::pair<ProductId, WarehouseId>, int> wanted;
    for (const OrderLine& line : lines) {
        if (!products_.contains(line.product)) {
            return Refusal{Reason::unknown_product, "no product " + line.product.value()};
        }
        if (!warehouses_.contains(line.warehouse)) {
            return Refusal{Reason::unknown_warehouse, "no warehouse " + line.warehouse.value()};
        }
        if (line.quantity <= 0) return Refusal{Reason::bad_quantity, "order a positive quantity"};
        const Cell* cell = find_cell(line.product, line.warehouse);
        const int available = cell != nullptr ? available_in(cell->batches, now) : 0;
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

    // 2. Prepare: choose the batches, build the reservation, and decide the
    //    alerts, all before the first count changes.
    struct Take {
        Batch* batch;
        int quantity;
    };
    struct Flag {
        Cell* cell;
        bool low;
    };
    std::vector<Take> takes;
    std::vector<Flag> flags;
    flags.reserve(wanted.size());
    Reservation reservation{ReservationId{next_reservation_}, {}, ReservationState::held};
    for (const auto& [key, quantity] : wanted) {
        const auto& [product, warehouse] = key;
        // Not null: the check found quantity > 0 available here.
        Cell* cell = find_cell(product, warehouse);
        const int available = available_in(cell->batches, now);
        int left = quantity;
        // FEFO: the batches are sorted by sooner(), so walking from the front
        // takes the stock that expires first.
        for (Batch& batch : cell->batches) {
            if (left == 0) break;
            if (batch.expired(now)) continue;  // no order may take expired stock
            const int take = std::min(left, batch.unreserved());
            if (take == 0) continue;  // this batch is fully reserved already
            reservation.allocations.push_back(Allocation{product, warehouse, batch.id, take});
            takes.push_back(Take{&batch, take});
            left -= take;
        }
        // left is 0 here: the check counted exactly these unexpired,
        // unreserved units, and found at least `quantity` of them.
        const bool low = plan_low(product, warehouse, *cell, available - quantity, alerts);
        flags.push_back(Flag{cell, low});
    }
    const ReservationId id = reservation.id;
    reservations_.emplace(id, std::move(reservation));  // may throw; nothing changed yet

    // 3. Apply. Nothing from here on allocates or throws.
    ++next_reservation_;
    for (const Take& take : takes) take.batch->reserved += take.quantity;
    for (const Flag& flag : flags) flag.cell->low = flag.low;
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
// Neither commit nor release can alert. Commit lowers on hand and reserved
// of unexpired batches by the same amount, so available stays the same;
// release raises available (unless the batch has expired: then the freed
// units count as expired), and may re-arm the alert.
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
    const TimePoint now = clock_.now();
    const bool shipping = target == ReservationState::committed;

    // Prepare: find every batch, and refuse to ship any that has expired,
    // before changing anything. The reservation then stays held.
    struct Take {
        Cell* cell;
        Batch* batch;
        int quantity;
    };
    std::vector<Take> takes;
    takes.reserve(reservation.allocations.size());
    for (const Allocation& allocation : reservation.allocations) {
        // Neither is null: a held allocation keeps its batch's reserved above
        // 0, and a batch is removed only when its on hand, and so its
        // reserved, is 0.
        Cell* cell = find_cell(allocation.product, allocation.warehouse);
        Batch* batch = find_batch(cell->batches, allocation.batch);
        if (shipping && batch->expired(now)) {
            return Refusal{Reason::batch_expired, name_of(id) + " holds batch " +
                                                      std::to_string(allocation.batch.value()) +
                                                      ", which has expired"};
        }
        takes.push_back(Take{cell, batch, allocation.quantity});
    }

    // Apply. Nothing below throws.
    for (const Take& take : takes) {
        take.batch->reserved -= take.quantity;
        if (shipping) take.batch->on_hand -= take.quantity;
    }
    // Only now remove emptied batches: erasing moves the batches after it,
    // so a Batch* in `takes` would point at the wrong batch if we erased
    // inside the loop above. std::erase_if (C++20) removes every match.
    for (std::size_t i = 0; i < takes.size(); ++i) {
        if (shipping) {
            std::erase_if(takes[i].cell->batches, is_empty);
        } else {
            rearm(reservation.allocations[i].product, *takes[i].cell, now);
        }
    }
    reservation.state = target;
    return target;
}
// [/snippet:finish]

// [snippet:transfer]
Result<std::vector<BatchMove>> Inventory::transfer(const ProductId& product,
                                                   const WarehouseId& from, const WarehouseId& to,
                                                   int quantity) {
    std::vector<LowStockAlert> alerts;
    Result<std::vector<BatchMove>> result = transfer_locked(product, from, to, quantity, alerts);
    deliver(alerts);  // no lock held
    return result;
}

// Check, prepare, apply again. Both warehouses change under the one lock, so
// no other thread can look between "taken from" and "added to".
Result<std::vector<BatchMove>> Inventory::transfer_locked(const ProductId& product,
                                                          const WarehouseId& from,
                                                          const WarehouseId& to, int quantity,
                                                          std::vector<LowStockAlert>& alerts) {
    const std::lock_guard lock(mutex_);
    const auto found = products_.find(product);
    if (found == products_.end()) {
        return Refusal{Reason::unknown_product, "no product " + product.value()};
    }
    // A loop over the addresses of the two ids, to check both the same way.
    for (const WarehouseId* warehouse : {&from, &to}) {
        if (!warehouses_.contains(*warehouse)) {
            return Refusal{Reason::unknown_warehouse, "no warehouse " + warehouse->value()};
        }
    }
    if (from == to) return Refusal{Reason::same_warehouse, "move stock between two warehouses"};
    if (quantity <= 0) return Refusal{Reason::bad_quantity, "move a positive quantity"};
    const TimePoint now = clock_.now();

    // 1. Check. Only unreserved, unexpired stock may move: reserved units
    //    belong to an order here, and expired units may not be used at all.
    Cell* source = find_cell(product, from);
    const int available = source != nullptr ? available_in(source->batches, now) : 0;
    if (quantity > available) {
        return Refusal{Reason::not_enough_available,
                       describe(product, from) + ": only " + std::to_string(available) +
                           " available"};
    }
    const Cell* existing = find_cell(product, to);
    const std::int64_t arriving_on = existing != nullptr ? on_hand_in(existing->batches) : 0;
    if (quantity > std::numeric_limits<int>::max() - arriving_on) {
        return Refusal{Reason::would_overflow, "too much " + describe(product, to)};
    }

    // 2. Prepare: choose the units, earliest expiry first, as reserve does.
    struct Take {
        Batch* batch;
        int quantity;
    };
    std::vector<Take> takes;
    std::vector<BatchMove> moves;  // also the result
    int left = quantity;
    for (Batch& batch : source->batches) {
        if (left == 0) break;
        if (batch.expired(now)) continue;
        const int take = std::min(left, batch.unreserved());
        if (take == 0) continue;
        takes.push_back(Take{&batch, take});
        moves.push_back(BatchMove{batch.id, batch.expires_on, take});
        left -= take;
    }
    // The destination cell (created empty the first time, which reads as
    // zero stock), with room for every move as a new batch, so add_batch
    // below cannot reallocate and so cannot throw. A std::map never moves
    // its entries, so `source` stays valid while `destination` is added.
    Cell& destination = found->second.stock[to];
    destination.batches.reserve(destination.batches.size() + moves.size());
    const bool source_low = plan_low(product, from, *source, available - quantity, alerts);

    // 3. Apply. Nothing below throws.
    for (std::size_t i = 0; i < takes.size(); ++i) {
        takes[i].batch->on_hand -= takes[i].quantity;
        // The batch keeps its id and date in its new warehouse.
        add_batch(destination.batches, Batch{moves[i].batch, moves[i].expires_on,
                                             moves[i].quantity, 0});
    }
    std::erase_if(source->batches, is_empty);  // after the loop, as in finish
    source->low = source_low;
    rearm(product, destination, now);
    // A returned local is moved, not copied, into the Result (C++20), so
    // this allocates nothing and cannot throw after the change.
    return moves;
}
// [/snippet:transfer]

// [snippet:review-expiry]
std::vector<ExpiredBatch> Inventory::review_expiry() {
    std::vector<LowStockAlert> alerts;
    std::vector<ExpiredBatch> report = review_locked(alerts);
    deliver(alerts);  // no lock held
    return report;
}

std::vector<ExpiredBatch> Inventory::review_locked(std::vector<LowStockAlert>& alerts) {
    const std::lock_guard lock(mutex_);
    const TimePoint now = clock_.now();
    std::vector<ExpiredBatch> report;
    std::vector<std::pair<Cell*, bool>> flags;  // each cell's new low flag
    // Prepare: the report, and an alert for each cell whose available has
    // fallen below its threshold since the inventory last looked.
    for (auto& [product_id, product] : products_) {
        for (auto& [warehouse_id, cell] : product.stock) {
            for (const Batch& batch : cell.batches) {
                if (!batch.expired(now)) continue;
                report.push_back(ExpiredBatch{product_id, warehouse_id, batch.id,
                                              batch.expires_on, batch.on_hand, batch.reserved});
            }
            const int available = available_in(cell.batches, now);
            flags.emplace_back(&cell, plan_low(product_id, warehouse_id, cell, available, alerts));
        }
    }
    // Apply: only the flags change.
    for (const auto& [cell, low] : flags) cell->low = low;
    return report;
}
// [/snippet:review-expiry]

StockLevel Inventory::level(const ProductId& product, const WarehouseId& warehouse) const {
    const std::lock_guard lock(mutex_);
    const Cell* cell = find_cell(product, warehouse);
    if (cell == nullptr) return StockLevel{};
    const TimePoint now = clock_.now();
    StockLevel level;
    for (const Batch& batch : cell->batches) {
        level.on_hand += batch.on_hand;
        level.reserved += batch.reserved;
        if (batch.expired(now)) level.expired += batch.unreserved();
    }
    return level;
}

std::vector<Batch> Inventory::batches(const ProductId& product,
                                      const WarehouseId& warehouse) const {
    const std::lock_guard lock(mutex_);
    const Cell* cell = find_cell(product, warehouse);
    return cell != nullptr ? cell->batches : std::vector<Batch>{};
}

std::optional<Reservation> Inventory::reservation(const ReservationId& id) const {
    const std::lock_guard lock(mutex_);
    const auto found = reservations_.find(id);
    if (found == reservations_.end()) return std::nullopt;
    return found->second;
}

std::int64_t Inventory::total_on_hand(const ProductId& product) const {
    const std::lock_guard lock(mutex_);
    const auto found = products_.find(product);
    if (found == products_.end()) return 0;
    std::int64_t total = 0;
    for (const auto& [warehouse, cell] : found->second.stock) total += on_hand_in(cell.batches);
    return total;
}

bool Inventory::invariants_hold() const {
    const std::lock_guard lock(mutex_);
    // What the held reservations have set aside, per batch in a warehouse.
    std::map<std::tuple<ProductId, WarehouseId, BatchId>, std::int64_t> held;
    for (const auto& [id, reservation] : reservations_) {
        if (reservation.state != ReservationState::held) continue;
        for (const Allocation& allocation : reservation.allocations) {
            if (allocation.quantity <= 0) return false;
            held[{allocation.product, allocation.warehouse, allocation.batch}] +=
                allocation.quantity;
        }
    }
    std::map<BatchId, Date> dates;  // one lot has one date, in every warehouse
    std::size_t matched = 0;
    for (const auto& [product_id, product] : products_) {
        for (const auto& [warehouse_id, cell] : product.stock) {
            if (on_hand_in(cell.batches) > std::numeric_limits<int>::max()) return false;
            for (std::size_t i = 0; i < cell.batches.size(); ++i) {
                const Batch& batch = cell.batches[i];
                if (batch.on_hand <= 0 || batch.reserved < 0 || batch.reserved > batch.on_hand) {
                    return false;
                }
                // Strictly in FEFO order, which also rules out an id twice.
                if (i > 0 && !sooner(cell.batches[i - 1], batch)) return false;
                // try_emplace keeps the first date seen for this id.
                if (dates.try_emplace(batch.id, batch.expires_on).first->second !=
                    batch.expires_on) {
                    return false;
                }
                const auto found = held.find({product_id, warehouse_id, batch.id});
                const std::int64_t expected = found != held.end() ? found->second : 0;
                if (found != held.end()) ++matched;
                if (batch.reserved != expected) return false;
            }
        }
    }
    return matched == held.size();  // no held allocation points at a missing batch
}

Inventory::Cell* Inventory::find_cell(const ProductId& product, const WarehouseId& warehouse) {
    const auto found = products_.find(product);
    if (found == products_.end()) return nullptr;
    const auto cell = found->second.stock.find(warehouse);
    return cell != found->second.stock.end() ? &cell->second : nullptr;
}

const Inventory::Cell* Inventory::find_cell(const ProductId& product,
                                            const WarehouseId& warehouse) const {
    const auto found = products_.find(product);
    if (found == products_.end()) return nullptr;
    const auto cell = found->second.stock.find(warehouse);
    return cell != found->second.stock.end() ? &cell->second : nullptr;
}

int Inventory::threshold_of(const ProductId& product) const {
    return products_.find(product)->second.threshold;  // callers pass known products
}

// [snippet:alerts]
// Once per crossing: alert only if the cell was not already low. The flag is
// stored by the caller when the change is applied.
bool Inventory::plan_low(const ProductId& product, const WarehouseId& warehouse,
                         const Cell& cell, int available_after,
                         std::vector<LowStockAlert>& alerts) const {
    const int threshold = threshold_of(product);
    const bool low = available_after < threshold;
    if (low && !cell.low) {
        alerts.push_back(LowStockAlert{product, warehouse, available_after, threshold});
    }
    return low;
}

// Only clears the flag, never sets it. Setting it here, with no alert sent,
// would swallow an alert that expiry had made due; leaving it clear lets the
// next drop or review_expiry send that alert.
void Inventory::rearm(const ProductId& product, Cell& cell, TimePoint now) const {
    if (available_in(cell.batches, now) >= threshold_of(product)) cell.low = false;
}

// Runs with no lock held, on the thread that made the change. noexcept: if
// the handler throws, the program stops (std::terminate) rather than lose a
// change the caller has not yet been told about.
void Inventory::deliver(const std::vector<LowStockAlert>& alerts) const noexcept {
    if (!on_low_stock_) return;  // no handler was given
    for (const LowStockAlert& alert : alerts) on_low_stock_(alert);
}
// [/snippet:alerts]

}  // namespace inventory
