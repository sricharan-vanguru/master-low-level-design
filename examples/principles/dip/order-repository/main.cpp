#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>

#include "before.hpp"
#include "kv_order_repository.hpp"
#include "kv_store.hpp"
#include "order.hpp"
#include "order_service.hpp"

namespace {

std::string money(long long cents) {
    char text[32];
    std::snprintf(text, sizeof text, "%lld.%02lld", cents / 100, cents % 100);
    return text;
}

void print(const Order& order) {
    std::cout << "  order " << order.id << " for " << order.customer << ": "
              << order.lines.size() << " line(s), " << money(total_cents(order)) << ", "
              << status_name(order.status) << '\n';
}

// The same morning for both versions; Service is before::OrderService or
// OrderService, which have the same member functions.
template <class Service>
void run_morning(Service& service) {
    const int first = service.place("Kim", {{"pen-blue", 3, 120}, {"notebook-a5", 1, 450}});
    const int second = service.place("Lee", {{"lamp-desk", 1, 2999}});
    service.ship(first);
    try {
        service.cancel(first);
    } catch (const std::logic_error& error) {
        std::cout << "  refused: " << error.what() << '\n';
    }
    service.cancel(second);
    print(service.get(first));
    print(service.get(second));
}

void print_rows(const kv::Store& store) {
    std::cout << "  stored rows:\n";
    for (const std::string& key : store.keys("")) {
        std::string row = store.get(key).value_or("");
        if (!row.empty() && row.back() == '\n') {
            row.pop_back();
        }
        for (std::size_t at = row.find('\n'); at != std::string::npos; at = row.find('\n', at)) {
            row.replace(at, 1, " / ");
        }
        std::cout << "    " << key << ": " << row << '\n';
    }
}

}  // namespace

int main() {
    std::cout << "before:\n";
    kv::Store old_store;
    before::OrderService old_service{old_store};
    run_morning(old_service);

    std::cout << "after:\n";
    // [snippet:wiring]
    // main is the only place that knows every module.
    // Declared in dependency order. Local variables are destroyed in the
    // reverse order, so the service goes first, then the repository, then
    // the store: nothing is destroyed while something still refers to it.
    kv::Store store;                       // the database client
    KvOrderRepository repository{store};   // the adapter; refers to store
    OrderService service{repository};      // the rules; refer to repository
    // [/snippet:wiring]
    run_morning(service);
    print_rows(store);
}
