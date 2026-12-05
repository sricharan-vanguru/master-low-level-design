// CS-18 step 1 demo: receive stock, reserve an order, ship one and cancel
// another, see the refusals and the low-stock alert, then let eight threads
// race for the last two lamps. Everything printed is deterministic: the race
// prints how many won, which is always two, and its one alert.

#include <atomic>
#include <iostream>
#include <latch>
#include <thread>
#include <vector>

#include "inventory.hpp"

using namespace inventory;

namespace {

void show(const Inventory& store, const ProductId& product, const WarehouseId& warehouse) {
    const StockLevel level = store.level(product, warehouse);
    std::cout << "  " << product.value() << " in " << warehouse.value()
              << ": on hand " << level.on_hand << ", reserved " << level.reserved
              << ", available " << level.available() << '\n';
}

// Prints "ok: <what>" or "refused (<reason>): <text>".
template <typename T, typename Print>
void report(const char* label, const Result<T>& result, Print print) {
    std::cout << label << ": ";
    if (result.ok()) {
        std::cout << "ok, ";
        print(result.value());
    } else {
        std::cout << "refused (" << to_string(result.reason()) << "): " << result.refusal().text;
    }
    std::cout << '\n';
}

void print_id(const ReservationId& id) { std::cout << "reservation " << id.value(); }
void print_state(ReservationState state) { std::cout << to_string(state); }

}  // namespace

int main() {
    // The handler runs after each change, with no lock held. Here it prints.
    Inventory store{[](const LowStockAlert& alert) {
        std::cout << "  ALERT: " << alert.product.value() << " in " << alert.warehouse.value()
                  << " is down to " << alert.available << " (threshold " << alert.threshold
                  << ")\n";
    }};
    const ProductId mug{"mug"};
    const ProductId lamp{"lamp"};
    const WarehouseId leeds{"leeds"};
    static_cast<void>(store.add_product(mug, "Blue mug", 5));
    static_cast<void>(store.add_product(lamp, "Desk lamp", 2));
    static_cast<void>(store.add_warehouse(leeds));

    std::cout << "== receive\n";
    static_cast<void>(store.receive(mug, leeds, 12));
    static_cast<void>(store.receive(lamp, leeds, 3));
    show(store, mug, leeds);
    show(store, lamp, leeds);

    std::cout << "== reserve\n";
    const Result<ReservationId> first = store.reserve({{mug, leeds, 4}, {lamp, leeds, 1}});
    report("order A (4 mugs, 1 lamp)", first, print_id);
    const Result<ReservationId> second = store.reserve({{mug, leeds, 4}});
    report("order B (4 mugs)", second, print_id);
    report("order C (1 mug, 5 lamps)", store.reserve({{mug, leeds, 1}, {lamp, leeds, 5}}),
           print_id);
    show(store, mug, leeds);
    show(store, lamp, leeds);

    std::cout << "== commit A, release B\n";
    report("commit A", store.commit(first.value()), print_state);
    report("commit A again", store.commit(first.value()), print_state);
    report("release B", store.release(second.value()), print_state);
    report("commit B", store.commit(second.value()), print_state);
    report("release 99", store.release(ReservationId{99}), print_state);
    show(store, mug, leeds);
    show(store, lamp, leeds);

    std::cout << "== eight threads race for the last 2 lamps\n";
    std::atomic<int> winners{0};
    {
        constexpr int threads = 8;
        std::latch start_together(threads);
        std::vector<std::jthread> pool;
        for (int t = 0; t < threads; ++t) {
            pool.emplace_back([&store, &lamp, &leeds, &winners, &start_together] {
                start_together.arrive_and_wait();
                if (store.reserve({{lamp, leeds, 1}}).ok()) ++winners;
            });
        }
    }  // the jthreads join here
    // Two lamps were left after order A shipped one, so two threads won. The
    // one that took available from 2 to 1 (below the threshold of 2) printed
    // the alert above, from its own thread, before the joins.
    std::cout << "  winners: " << winners.load() << '\n';
    show(store, lamp, leeds);
    std::cout << "invariants hold: " << (store.invariants_hold() ? "yes" : "no") << '\n';
}
