// Step 1: products, warehouses, stock held as on hand and reserved,
// reservations that commit or release, low-stock alerts, and real threads.
// Tests are named after the acceptance criteria on the CS-18 page
// (ac_<group>_<number>). The World helpers check the invariants after every
// operation they run. Group 6 starts real threads, so this file carries the
// concurrency label and the tsan preset runs it.

#include <atomic>
#include <cstddef>
#include <latch>
#include <limits>
#include <map>
#include <mutex>
#include <ostream>
#include <random>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "inventory.hpp"
#include "lld_test.hpp"

using namespace inventory;

namespace inventory {
std::ostream& operator<<(std::ostream& out, Reason reason) { return out << to_string(reason); }
std::ostream& operator<<(std::ostream& out, ReservationState state) {
    return out << to_string(state);
}
std::ostream& operator<<(std::ostream& out, Move move) { return out << static_cast<int>(move); }
}  // namespace inventory

namespace {

const ProductId apple{"apple"};
const ProductId pear{"pear"};
const WarehouseId north{"north"};
const WarehouseId south{"south"};

// [snippet:world]
// An inventory with two products and two warehouses, and a record of every
// alert it sent. Alerts may arrive from several threads at once, so the
// record has a mutex of its own. The record is declared before the
// inventory, so it is destroyed after it: the handler never sees a dead
// vector.
struct World {
    std::mutex alerts_mutex;
    std::vector<LowStockAlert> alerts;
    Inventory inventory{[this](const LowStockAlert& alert) {
        const std::lock_guard lock(alerts_mutex);
        alerts.push_back(alert);
    }};

    explicit World(int apple_threshold = 3, int pear_threshold = 0) {
        LLD_CHECK(inventory.add_product(apple, "Apple", apple_threshold).ok());
        LLD_CHECK(inventory.add_product(pear, "Pear", pear_threshold).ok());
        LLD_CHECK(inventory.add_warehouse(north).ok());
        LLD_CHECK(inventory.add_warehouse(south).ok());
    }

    // Stock arrives. (Step 2 changes only this helper: it adds a date.)
    void receive(const ProductId& product, const WarehouseId& warehouse, int quantity) {
        LLD_CHECK(inventory.receive(product, warehouse, quantity).ok());
        LLD_CHECK(inventory.invariants_hold());
    }
    Result<ReservationId> reserve(const std::vector<OrderLine>& lines) {
        Result<ReservationId> result = inventory.reserve(lines);
        LLD_CHECK(inventory.invariants_hold());
        return result;
    }
    Result<ReservationState> commit(const ReservationId& id) {
        Result<ReservationState> result = inventory.commit(id);
        LLD_CHECK(inventory.invariants_hold());
        return result;
    }
    Result<ReservationState> release(const ReservationId& id) {
        Result<ReservationState> result = inventory.release(id);
        LLD_CHECK(inventory.invariants_hold());
        return result;
    }
    // By value: LLD_CHECK_EQ keeps a reference to what it is given, and a
    // reference into the temporary std::optional would dangle.
    [[nodiscard]] ReservationState state(const ReservationId& id) const {
        return inventory.reservation(id).value().state;
    }
    [[nodiscard]] int available(const ProductId& product, const WarehouseId& warehouse) const {
        return inventory.level(product, warehouse).available();
    }
    [[nodiscard]] std::size_t alert_count() {
        const std::lock_guard lock(alerts_mutex);
        return alerts.size();
    }
};
// [/snippet:world]

}  // namespace

// ---- 1. Products, warehouses, receiving -----------------------------------

LLD_TEST(ac_1_1_receiving_raises_on_hand_and_available) {
    World world;
    LLD_CHECK_EQ(world.inventory.level(apple, north).on_hand, 0);
    const Result<StockLevel> level = world.inventory.receive(apple, north, 10);
    LLD_CHECK(level.ok());
    LLD_CHECK_EQ(level.value().on_hand, 10);
    world.receive(apple, north, 5);
    LLD_CHECK_EQ(world.inventory.level(apple, north).on_hand, 15);
    LLD_CHECK_EQ(world.available(apple, north), 15);
    // Stock is per warehouse: south is untouched.
    LLD_CHECK_EQ(world.inventory.level(apple, south).on_hand, 0);
}

LLD_TEST(ac_1_2_receive_refuses_unknown_ids_and_bad_quantities) {
    World world;
    world.receive(apple, north, 4);
    LLD_CHECK_EQ(world.inventory.receive(ProductId{"plum"}, north, 1).reason(),
                 Reason::unknown_product);
    LLD_CHECK_EQ(world.inventory.receive(apple, WarehouseId{"east"}, 1).reason(),
                 Reason::unknown_warehouse);
    LLD_CHECK_EQ(world.inventory.receive(apple, north, 0).reason(), Reason::bad_quantity);
    LLD_CHECK_EQ(world.inventory.receive(apple, north, -3).reason(), Reason::bad_quantity);
    LLD_CHECK_EQ(world.inventory.level(apple, north).on_hand, 4);  // nothing changed
    LLD_CHECK(world.inventory.invariants_hold());
}

LLD_TEST(ac_1_3_ids_must_be_new_and_thresholds_not_negative) {
    World world;
    LLD_CHECK_EQ(world.inventory.add_product(apple, "Again", 1).reason(), Reason::already_exists);
    LLD_CHECK_EQ(world.inventory.add_warehouse(north).reason(), Reason::already_exists);
    LLD_CHECK_EQ(world.inventory.add_product(ProductId{"plum"}, "Plum", -1).reason(),
                 Reason::bad_threshold);
    // The refused plum was not added.
    LLD_CHECK_EQ(world.inventory.receive(ProductId{"plum"}, north, 1).reason(),
                 Reason::unknown_product);
}

LLD_TEST(ac_1_4_receive_refuses_a_count_that_would_overflow) {
    World world;
    world.receive(apple, north, std::numeric_limits<int>::max() - 1);
    LLD_CHECK_EQ(world.inventory.receive(apple, north, 2).reason(), Reason::would_overflow);
    world.receive(apple, north, 1);  // exactly the largest count is fine
    LLD_CHECK_EQ(world.inventory.level(apple, north).on_hand, std::numeric_limits<int>::max());
}

// ---- 2. Reserving ----------------------------------------------------------

// [snippet:reserve-tests]
LLD_TEST(ac_2_1_reserving_sets_stock_aside_without_removing_it) {
    World world;
    world.receive(apple, north, 10);
    const Result<ReservationId> id = world.reserve({{apple, north, 4}});
    LLD_CHECK(id.ok());
    const StockLevel level = world.inventory.level(apple, north);
    LLD_CHECK_EQ(level.on_hand, 10);  // still on the shelf
    LLD_CHECK_EQ(level.reserved, 4);
    LLD_CHECK_EQ(level.available(), 6);
    LLD_CHECK_EQ(world.state(id.value()), ReservationState::held);
}

LLD_TEST(ac_2_2_an_order_is_reserved_in_full_or_not_at_all) {
    World world;
    world.receive(apple, north, 10);
    world.receive(pear, south, 2);
    // The apple line could be met, the pear line cannot: nothing is reserved.
    const Result<ReservationId> refused = world.reserve({{apple, north, 3}, {pear, south, 5}});
    LLD_CHECK(!refused.ok());
    LLD_CHECK_EQ(refused.reason(), Reason::not_enough_available);
    LLD_CHECK_EQ(world.inventory.level(apple, north).reserved, 0);
    LLD_CHECK_EQ(world.inventory.level(pear, south).reserved, 0);
    // Both lines met: both reserved.
    LLD_CHECK(world.reserve({{apple, north, 3}, {pear, south, 2}}).ok());
    LLD_CHECK_EQ(world.inventory.level(apple, north).reserved, 3);
    LLD_CHECK_EQ(world.inventory.level(pear, south).reserved, 2);
}

LLD_TEST(ac_2_3_lines_for_the_same_stock_are_added_together) {
    World world;
    world.receive(apple, north, 5);
    // 3 + 3 > 5, though each line alone would fit.
    LLD_CHECK_EQ(world.reserve({{apple, north, 3}, {apple, north, 3}}).reason(),
                 Reason::not_enough_available);
    LLD_CHECK_EQ(world.inventory.level(apple, north).reserved, 0);
    const Result<ReservationId> id = world.reserve({{apple, north, 2}, {apple, north, 3}});
    LLD_CHECK(id.ok());
    LLD_CHECK_EQ(world.inventory.level(apple, north).reserved, 5);
    // Kept as one merged line.
    const std::vector<OrderLine> lines = world.inventory.reservation(id.value())->lines;
    LLD_CHECK_EQ(lines.size(), std::size_t{1});
    LLD_CHECK_EQ(lines.front().quantity, 5);
}
// [/snippet:reserve-tests]

LLD_TEST(ac_2_4_bad_orders_are_refused_with_a_reason) {
    World world;
    world.receive(apple, north, 5);
    LLD_CHECK_EQ(world.reserve({}).reason(), Reason::empty_order);
    LLD_CHECK_EQ(world.reserve({{ProductId{"plum"}, north, 1}}).reason(), Reason::unknown_product);
    LLD_CHECK_EQ(world.reserve({{apple, WarehouseId{"east"}, 1}}).reason(),
                 Reason::unknown_warehouse);
    LLD_CHECK_EQ(world.reserve({{apple, north, 0}}).reason(), Reason::bad_quantity);
    LLD_CHECK_EQ(world.reserve({{apple, north, 1}, {apple, north, -1}}).reason(),
                 Reason::bad_quantity);
    // Known product and warehouse, but no stock was ever received there.
    LLD_CHECK_EQ(world.reserve({{apple, south, 1}}).reason(), Reason::not_enough_available);
    // The refusal text names the stock.
    LLD_CHECK_EQ(world.reserve({{apple, north, 6}}).refusal().text,
                 std::string("apple in north: only 5 available"));
    LLD_CHECK_EQ(world.inventory.level(apple, north).reserved, 0);
}

LLD_TEST(ac_2_5_the_last_unit_can_be_reserved_and_then_no_more) {
    World world;
    world.receive(apple, north, 2);
    LLD_CHECK(world.reserve({{apple, north, 1}}).ok());
    LLD_CHECK(world.reserve({{apple, north, 1}}).ok());
    LLD_CHECK_EQ(world.available(apple, north), 0);
    LLD_CHECK_EQ(world.reserve({{apple, north, 1}}).reason(), Reason::not_enough_available);
}

LLD_TEST(ac_2_6_reservation_ids_are_unique_and_a_refusal_uses_none) {
    World world;
    world.receive(apple, north, 5);
    const ReservationId first = world.reserve({{apple, north, 1}}).value();
    LLD_CHECK(!world.reserve({{apple, north, 99}}).ok());
    const ReservationId second = world.reserve({{apple, north, 1}}).value();
    LLD_CHECK_EQ(first.value(), std::uint64_t{1});
    LLD_CHECK_EQ(second.value(), std::uint64_t{2});
}

// ---- 3. Commit, release, and the reservation state machine -----------------

// [snippet:finish-tests]
LLD_TEST(ac_3_1_commit_ships_the_stock) {
    World world;
    world.receive(apple, north, 10);
    const ReservationId id = world.reserve({{apple, north, 4}}).value();
    LLD_CHECK_EQ(world.commit(id).value(), ReservationState::committed);
    const StockLevel level = world.inventory.level(apple, north);
    LLD_CHECK_EQ(level.on_hand, 6);  // gone from the shelf
    LLD_CHECK_EQ(level.reserved, 0);
    LLD_CHECK_EQ(level.available(), 6);  // the same as while it was held
}

LLD_TEST(ac_3_2_release_frees_the_stock) {
    World world;
    world.receive(apple, north, 10);
    const ReservationId id = world.reserve({{apple, north, 4}}).value();
    LLD_CHECK_EQ(world.release(id).value(), ReservationState::released);
    const StockLevel level = world.inventory.level(apple, north);
    LLD_CHECK_EQ(level.on_hand, 10);
    LLD_CHECK_EQ(level.reserved, 0);
    LLD_CHECK_EQ(level.available(), 10);
}

LLD_TEST(ac_3_3_commit_twice_ships_once) {
    World world;
    world.receive(apple, north, 10);
    const ReservationId id = world.reserve({{apple, north, 4}}).value();
    LLD_CHECK(world.commit(id).ok());
    const Result<ReservationState> again = world.commit(id);
    LLD_CHECK(again.ok());  // a retry succeeds...
    LLD_CHECK_EQ(again.value(), ReservationState::committed);
    LLD_CHECK_EQ(world.inventory.level(apple, north).on_hand, 6);  // ...and ships nothing more
}

LLD_TEST(ac_3_4_release_twice_frees_once) {
    World world;
    world.receive(apple, north, 10);
    const ReservationId kept = world.reserve({{apple, north, 3}}).value();
    const ReservationId id = world.reserve({{apple, north, 4}}).value();
    LLD_CHECK(world.release(id).ok());
    LLD_CHECK(world.release(id).ok());
    // A second release must not free the 3 that `kept` still holds.
    LLD_CHECK_EQ(world.inventory.level(apple, north).reserved, 3);
    LLD_CHECK_EQ(world.state(kept), ReservationState::held);
}

LLD_TEST(ac_3_5_a_finished_reservation_cannot_take_the_other_ending) {
    World world;
    world.receive(apple, north, 10);
    const ReservationId shipped = world.reserve({{apple, north, 2}}).value();
    const ReservationId cancelled = world.reserve({{apple, north, 3}}).value();
    LLD_CHECK(world.commit(shipped).ok());
    LLD_CHECK(world.release(cancelled).ok());
    LLD_CHECK_EQ(world.release(shipped).reason(), Reason::already_committed);
    LLD_CHECK_EQ(world.commit(cancelled).reason(), Reason::already_released);
    LLD_CHECK_EQ(world.state(shipped), ReservationState::committed);
    LLD_CHECK_EQ(world.state(cancelled), ReservationState::released);
    const StockLevel level = world.inventory.level(apple, north);
    LLD_CHECK_EQ(level.on_hand, 8);
    LLD_CHECK_EQ(level.reserved, 0);
}
// [/snippet:finish-tests]

LLD_TEST(ac_3_6_an_unknown_reservation_is_refused) {
    World world;
    LLD_CHECK_EQ(world.commit(ReservationId{42}).reason(), Reason::unknown_reservation);
    LLD_CHECK_EQ(world.release(ReservationId{42}).reason(), Reason::unknown_reservation);
    LLD_CHECK(!world.inventory.reservation(ReservationId{42}).has_value());
}

// Every (from, to) pair, so the table on the page and the code agree.
LLD_TEST(ac_3_7_only_the_legal_moves_are_allowed) {
    using S = ReservationState;
    LLD_CHECK_EQ(classify(S::held, S::committed), Move::apply);
    LLD_CHECK_EQ(classify(S::held, S::released), Move::apply);
    LLD_CHECK_EQ(classify(S::committed, S::committed), Move::repeat);
    LLD_CHECK_EQ(classify(S::released, S::released), Move::repeat);
    LLD_CHECK_EQ(classify(S::committed, S::released), Move::illegal);
    LLD_CHECK_EQ(classify(S::released, S::committed), Move::illegal);
    LLD_CHECK_EQ(classify(S::held, S::held), Move::illegal);
    LLD_CHECK_EQ(classify(S::committed, S::held), Move::illegal);
    LLD_CHECK_EQ(classify(S::released, S::held), Move::illegal);
}

// ---- 4. Invariants under a long random run ---------------------------------

// [snippet:random-test]
// 4,000 random operations from a fixed seed (so every run is the same). After
// each one the inventory's own invariants must hold, and its counts must match
// a simple model kept here: on hand = received - shipped, reserved = what the
// held reservations hold.
LLD_TEST(ac_4_1_random_operations_keep_every_invariant) {
    World world(5, 2);
    std::mt19937 random(2026);
    const std::vector<ProductId> products{apple, pear};
    const std::vector<WarehouseId> warehouses{north, south};
    std::map<std::pair<ProductId, WarehouseId>, StockLevel> model;
    std::vector<ReservationId> ids;
    // A number from 0 to n - 1.
    auto pick = [&random](int n) { return std::uniform_int_distribution<int>(0, n - 1)(random); };
    for (int step = 0; step < 4000; ++step) {
        const ProductId& product = products[static_cast<std::size_t>(pick(2))];
        const WarehouseId& warehouse = warehouses[static_cast<std::size_t>(pick(2))];
        StockLevel& expected = model[{product, warehouse}];
        switch (pick(4)) {
            case 0: {
                const int quantity = 1 + pick(6);
                world.receive(product, warehouse, quantity);
                expected.on_hand += quantity;
                break;
            }
            case 1: {
                const int quantity = 1 + pick(4);
                const Result<ReservationId> id = world.reserve({{product, warehouse, quantity}});
                // It must succeed exactly when the model says there is enough.
                LLD_CHECK_EQ(id.ok(), quantity <= expected.available());
                if (id.ok()) {
                    expected.reserved += quantity;
                    ids.push_back(id.value());
                }
                break;
            }
            default: {  // commit or release a random earlier reservation
                if (ids.empty()) break;
                const auto which = static_cast<std::size_t>(pick(static_cast<int>(ids.size())));
                const ReservationId id = ids[which];
                const Reservation before = *world.inventory.reservation(id);
                const bool commit = pick(2) == 0;
                const Result<ReservationState> result =
                    commit ? world.commit(id) : world.release(id);
                const ReservationState target =
                    commit ? ReservationState::committed : ReservationState::released;
                // Legal or a repeat: success. The other ending: refused.
                LLD_CHECK_EQ(result.ok(), classify(before.state, target) != Move::illegal);
                if (before.state == ReservationState::held) {
                    StockLevel& line = model[{before.lines[0].product, before.lines[0].warehouse}];
                    line.reserved -= before.lines[0].quantity;
                    if (commit) line.on_hand -= before.lines[0].quantity;
                }
                break;
            }
        }
        for (const auto& [key, level] : model) {
            const StockLevel actual = world.inventory.level(key.first, key.second);
            LLD_CHECK_EQ(actual.on_hand, level.on_hand);
            LLD_CHECK_EQ(actual.reserved, level.reserved);
        }
    }
}
// [/snippet:random-test]

// ---- 5. Low-stock alerts ---------------------------------------------------

// [snippet:alert-tests]
LLD_TEST(ac_5_1_an_alert_fires_when_available_drops_below_the_threshold) {
    World world;  // apple threshold 3
    world.receive(apple, north, 10);
    LLD_CHECK(world.reserve({{apple, north, 7}}).ok());  // available 3: not below 3
    LLD_CHECK_EQ(world.alert_count(), std::size_t{0});
    LLD_CHECK(world.reserve({{apple, north, 1}}).ok());  // available 2: below
    LLD_CHECK_EQ(world.alert_count(), std::size_t{1});
    const LowStockAlert& alert = world.alerts.front();
    LLD_CHECK(alert.product == apple);
    LLD_CHECK(alert.warehouse == north);
    LLD_CHECK_EQ(alert.available, 2);
    LLD_CHECK_EQ(alert.threshold, 3);
}

LLD_TEST(ac_5_2_no_second_alert_while_still_below) {
    World world;
    world.receive(apple, north, 10);
    LLD_CHECK(world.reserve({{apple, north, 8}}).ok());  // 2: alert
    LLD_CHECK(world.reserve({{apple, north, 1}}).ok());  // 1: still below
    LLD_CHECK(world.reserve({{apple, north, 1}}).ok());  // 0: still below
    LLD_CHECK_EQ(world.alert_count(), std::size_t{1});
}

LLD_TEST(ac_5_3_rising_back_to_the_threshold_rearms_the_alert) {
    World world;
    world.receive(apple, north, 10);
    const ReservationId first = world.reserve({{apple, north, 8}}).value();  // 2: alert 1
    LLD_CHECK(world.release(first).ok());                                   // 10: re-armed
    LLD_CHECK(world.reserve({{apple, north, 9}}).ok());                     // 1: alert 2
    world.receive(apple, north, 5);                                         // 6: re-armed
    LLD_CHECK(world.reserve({{apple, north, 4}}).ok());                     // 2: alert 3
    LLD_CHECK_EQ(world.alert_count(), std::size_t{3});
}

LLD_TEST(ac_5_4_commit_and_refusals_send_no_alert) {
    World world;
    world.receive(apple, north, 10);
    const ReservationId id = world.reserve({{apple, north, 6}}).value();  // 4: no alert
    LLD_CHECK(world.commit(id).ok());  // on hand 4, available still 4
    LLD_CHECK(!world.reserve({{apple, north, 9}}).ok());
    LLD_CHECK_EQ(world.alert_count(), std::size_t{0});
}

LLD_TEST(ac_5_5_a_threshold_of_zero_never_alerts) {
    World world;  // pear threshold 0
    world.receive(pear, north, 3);
    LLD_CHECK(world.reserve({{pear, north, 3}}).ok());
    LLD_CHECK_EQ(world.alert_count(), std::size_t{0});
}

LLD_TEST(ac_5_6_one_order_alerts_once_for_each_count_it_takes_below) {
    World world(3, 3);
    world.receive(apple, north, 4);
    world.receive(pear, south, 4);
    LLD_CHECK(world.reserve({{apple, north, 2}, {pear, south, 3}, {apple, north, 1}}).ok());
    LLD_CHECK_EQ(world.alert_count(), std::size_t{2});
}

// The handler calls back into the inventory. If the alert were delivered
// while the lock was held, that call would deadlock (std::mutex is not
// recursive). It also sees the change already made.
LLD_TEST(ac_5_7_the_handler_runs_after_the_change_with_no_lock_held) {
    Inventory* self = nullptr;
    int seen = -1;
    // The lambda captures by reference; `self` is set before any alert fires.
    Inventory inventory{[&self, &seen](const LowStockAlert& alert) {
        seen = self->level(alert.product, alert.warehouse).available();
    }};
    self = &inventory;
    LLD_CHECK(inventory.add_product(apple, "Apple", 3).ok());
    LLD_CHECK(inventory.add_warehouse(north).ok());
    LLD_CHECK(inventory.receive(apple, north, 5).ok());
    LLD_CHECK(inventory.reserve({{apple, north, 4}}).ok());
    LLD_CHECK_EQ(seen, 1);
}
// [/snippet:alert-tests]

// ---- 6. Real threads (label: concurrency) ----------------------------------

// [snippet:thread-tests]
// Thirty-two threads wait at a latch, so they all try to reserve one apple at
// the same moment, with five on the shelf. Exactly five may win, every round,
// and the crossing below the threshold must alert exactly once.
LLD_TEST(ac_6_1_many_threads_racing_for_the_last_units_have_exactly_the_right_winners) {
    constexpr int threads = 32;
    for (int round = 0; round < 50; ++round) {
        World world;  // apple threshold 3
        world.receive(apple, north, 5);
        std::vector<int> won(threads, 0);
        std::vector<int> wrong_refusal(threads, 0);
        {
            std::latch start_together(threads);
            std::vector<std::jthread> pool;
            for (int t = 0; t < threads; ++t) {
                // Each thread writes only its own elements, so the writes do
                // not race; the joins below make them visible here.
                pool.emplace_back([&world, &won, &wrong_refusal, &start_together, t] {
                    start_together.arrive_and_wait();
                    const Result<ReservationId> id = world.inventory.reserve({{apple, north, 1}});
                    const auto slot = static_cast<std::size_t>(t);
                    won[slot] = id.ok() ? 1 : 0;
                    if (!id.ok() && id.reason() != Reason::not_enough_available) {
                        wrong_refusal[slot] = 1;
                    }
                });
            }
        }  // jthreads join here
        int winners = 0;
        int wrong = 0;
        for (int t = 0; t < threads; ++t) {
            winners += won[static_cast<std::size_t>(t)];
            wrong += wrong_refusal[static_cast<std::size_t>(t)];
        }
        LLD_CHECK_EQ(winners, 5);
        LLD_CHECK_EQ(wrong, 0);
        LLD_CHECK_EQ(world.inventory.level(apple, north).reserved, 5);
        LLD_CHECK_EQ(world.available(apple, north), 0);
        LLD_CHECK_EQ(world.alert_count(), std::size_t{1});
        LLD_CHECK(world.inventory.invariants_hold());
    }
}

// Half the threads commit one reservation while the other half release it.
// Exactly one ending wins: every call asking for it succeeds, every call
// asking for the other is refused, and the stock moves once.
LLD_TEST(ac_6_2_racing_commit_and_release_pick_one_ending) {
    constexpr int threads = 16;
    for (int round = 0; round < 50; ++round) {
        World world;
        world.receive(apple, north, 10);
        const ReservationId id = world.inventory.reserve({{apple, north, 4}}).value();
        std::vector<int> ok(threads, 0);
        {
            std::latch start_together(threads);
            std::vector<std::jthread> pool;
            for (int t = 0; t < threads; ++t) {
                pool.emplace_back([&world, &ok, &start_together, &id, t] {
                    start_together.arrive_and_wait();
                    const bool done = t % 2 == 0 ? world.inventory.commit(id).ok()
                                                 : world.inventory.release(id).ok();
                    ok[static_cast<std::size_t>(t)] = done ? 1 : 0;
                });
            }
        }
        const ReservationState ending = world.inventory.reservation(id)->state;
        LLD_CHECK(ending != ReservationState::held);
        const int winning_parity = ending == ReservationState::committed ? 0 : 1;
        for (int t = 0; t < threads; ++t) {
            LLD_CHECK_EQ(ok[static_cast<std::size_t>(t)], t % 2 == winning_parity ? 1 : 0);
        }
        const StockLevel level = world.inventory.level(apple, north);
        LLD_CHECK_EQ(level.on_hand, ending == ReservationState::committed ? 6 : 10);
        LLD_CHECK_EQ(level.reserved, 0);
        LLD_CHECK(world.inventory.invariants_hold());
    }
}

// Eight threads each run 300 orders of two lines that they then commit or
// release. Afterwards on hand must equal what was received minus what the
// threads shipped, and nothing may stay reserved.
LLD_TEST(ac_6_3_orders_in_parallel_keep_the_counts_exact) {
    constexpr int threads = 8;
    World world;
    world.receive(apple, north, 1000);
    world.receive(pear, south, 1000);
    std::vector<int> shipped(threads, 0);
    {
        std::latch start_together(threads);
        std::vector<std::jthread> pool;
        for (int t = 0; t < threads; ++t) {
            pool.emplace_back([&world, &shipped, &start_together, t] {
                start_together.arrive_and_wait();
                for (int i = 0; i < 300; ++i) {
                    const int quantity = 1 + (i + t) % 2;
                    const Result<ReservationId> id =
                        world.inventory.reserve({{apple, north, quantity}, {pear, south, 1}});
                    if (!id.ok()) continue;  // ran out: allowed, and counted as not shipped
                    if (i % 3 == 0) {
                        static_cast<void>(world.inventory.release(id.value()));
                    } else if (world.inventory.commit(id.value()).ok()) {
                        shipped[static_cast<std::size_t>(t)] += quantity;
                    }
                }
            });
        }
    }
    int total_shipped = 0;
    for (const int s : shipped) total_shipped += s;
    const StockLevel level = world.inventory.level(apple, north);
    LLD_CHECK_EQ(level.on_hand, 1000 - total_shipped);
    LLD_CHECK_EQ(level.reserved, 0);
    LLD_CHECK_EQ(world.inventory.level(pear, south).reserved, 0);
    LLD_CHECK(world.inventory.invariants_hold());
}
// [/snippet:thread-tests]
