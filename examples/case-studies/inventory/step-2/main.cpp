// CS-18 step 2 demo: milk arrives in batches with expiry dates, an order
// takes the earliest expiry first, stock moves between warehouses keeping
// its dates, time passes and the expiry review reports and alerts, and two
// threads move stock back and forth while the total stays the same. The
// clock is a ManualClock, so every line printed is the same on every run.

#include <atomic>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "inventory.hpp"

using namespace inventory;
using namespace std::chrono;

namespace {

// 2026-12-04 style. year_month_day splits a day count into its calendar
// parts; the casts turn each part into a plain number to print.
std::string format(Date date) {
    const year_month_day ymd{date};
    std::ostringstream out;
    out << static_cast<int>(ymd.year()) << '-' << std::setfill('0') << std::setw(2)
        << static_cast<unsigned>(ymd.month()) << '-' << std::setw(2)
        << static_cast<unsigned>(ymd.day());
    return out.str();
}

void show(const Inventory& store, const ProductId& product, const WarehouseId& warehouse) {
    const StockLevel level = store.level(product, warehouse);
    std::cout << "  " << product.value() << " in " << warehouse.value() << ": on hand "
              << level.on_hand << ", reserved " << level.reserved << ", expired "
              << level.expired << ", available " << level.available() << '\n';
    for (const Batch& batch : store.batches(product, warehouse)) {
        std::cout << "    batch " << batch.id.value() << " expires " << format(batch.expires_on)
                  << ": " << batch.on_hand << " on hand, " << batch.reserved << " reserved\n";
    }
}

void refused(const char* label, const Refusal& refusal) {
    std::cout << label << ": refused (" << to_string(refusal.reason) << "): " << refusal.text
              << '\n';
}

}  // namespace

int main() {
    ManualClock clock{sys_days{2026y / 12 / 1} + 9h};  // 09:00 on 1 December
    // The alert handler prints, unless `quiet` is set. The threads at the end
    // set it: their alerts depend on how the threads interleave, and this
    // demo prints only what is the same on every run.
    std::atomic<bool> quiet{false};
    Inventory store{clock, [&quiet](const LowStockAlert& alert) {
                        if (quiet.load()) return;
                        std::cout << "  ALERT: " << alert.product.value() << " in "
                                  << alert.warehouse.value() << " is down to " << alert.available
                                  << " (threshold " << alert.threshold << ")\n";
                    }};
    const ProductId milk{"milk"};
    const WarehouseId leeds{"leeds"};
    const WarehouseId york{"york"};
    static_cast<void>(store.add_product(milk, "Milk, 1 litre", 4));
    static_cast<void>(store.add_warehouse(leeds));
    static_cast<void>(store.add_warehouse(york));

    std::cout << "== three deliveries to leeds\n";
    static_cast<void>(store.receive(milk, leeds, 6, sys_days{2026y / 12 / 4}));
    static_cast<void>(store.receive(milk, leeds, 5, sys_days{2026y / 12 / 2}));
    static_cast<void>(store.receive(milk, leeds, 4, sys_days{2026y / 12 / 8}));
    const Result<BatchId> stale = store.receive(milk, leeds, 3, sys_days{2026y / 11 / 30});
    refused("a delivery dated 2026-11-30", stale.refusal());
    show(store, milk, leeds);

    std::cout << "== reserve 7: earliest expiry first\n";
    const ReservationId order = store.reserve({{milk, leeds, 7}}).value();
    // Keep the copy in a named variable: looping straight over
    // store.reservation(order)->allocations would loop over a member of a
    // temporary std::optional that is destroyed before the loop body runs.
    const Reservation reserved = store.reservation(order).value();
    for (const Allocation& allocation : reserved.allocations) {
        std::cout << "  " << allocation.quantity << " from batch " << allocation.batch.value()
                  << '\n';
    }

    std::cout << "== move 5 from leeds to york\n";
    const Result<std::vector<BatchMove>> moved = store.transfer(milk, leeds, york, 5);
    for (const BatchMove& move : moved.value()) {
        std::cout << "  moved " << move.quantity << " of batch " << move.batch.value()
                  << " (expires " << format(move.expires_on) << ")\n";
    }
    refused("move 20 more", store.transfer(milk, leeds, york, 20).refusal());
    show(store, milk, leeds);
    show(store, milk, york);

    std::cout << "== ship the order\n";
    std::cout << "commit: " << to_string(store.commit(order).value()) << '\n';
    show(store, milk, leeds);

    std::cout << "== three days later (09:00 on 4 December)\n";
    clock.advance(72h);
    for (const ExpiredBatch& expired : store.review_expiry()) {
        std::cout << "  expired: batch " << expired.batch.value() << " of "
                  << expired.product.value() << " in " << expired.warehouse.value() << ", "
                  << expired.on_hand << " on hand (expired " << format(expired.expires_on)
                  << ")\n";
    }
    show(store, milk, york);
    refused("reserve 2 in york", store.reserve({{milk, york, 2}}).refusal());

    std::cout << "== two threads move 1 at a time, 200 times each, opposite ways\n";
    std::cout << "  total before: " << store.total_on_hand(milk) << '\n';
    quiet.store(true);
    {
        // Each thread may be refused when its source runs dry; that is fine.
        // Only the total matters here, and it cannot change.
        std::jthread there([&] {
            for (int i = 0; i < 200; ++i) static_cast<void>(store.transfer(milk, leeds, york, 1));
        });
        std::jthread back([&] {
            for (int i = 0; i < 200; ++i) static_cast<void>(store.transfer(milk, york, leeds, 1));
        });
    }  // both join here
    std::cout << "  total after: " << store.total_on_hand(milk) << '\n';
    std::cout << "invariants hold: " << (store.invariants_hold() ? "yes" : "no") << '\n';
}
