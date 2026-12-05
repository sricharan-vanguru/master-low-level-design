// [snippet:main]
#include "cached_products.hpp"
#include "clock.hpp"
#include "products.hpp"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

// Lets the code write durations as 10s, 30s, or 29'999ms.
using namespace std::chrono_literals;

// namespace { ... } with no name keeps these helpers private to this file.
namespace {

// Prices are whole cents, to avoid rounding errors; this turns 250 into
// "2.50". cents / 100 is the whole units (integer division drops the
// rest) and cents % 100 the cents left over. setw(2) with setfill('0')
// prints that remainder as two digits, so 5 cents shows as "05".
std::string price(long long cents) {
    std::ostringstream text;  // builds a string with the same << as std::cout
    text << cents / 100 << '.' << std::setw(2) << std::setfill('0') << cents % 100;
    return text.str();
}

// Prints one line of the demo: a label, the product or "not found", and
// how many times the store has been read so far, which shows whether
// the answer came from the cache.
void show(const std::string& what, const std::optional<shop::Product>& product,
          const shop::InMemoryStore& store) {
    std::cout << what << ": ";
    if (product) {
        std::cout << product->name << ' ' << price(product->price_cents);
    } else {
        std::cout << "not found";
    }
    std::cout << " (store reads: " << store.reads() << ")\n";
}

}  // namespace

int main() {
    // Declared first, so they outlive the proxy that points at them.
    cache::ManualClock clock;
    shop::InMemoryStore store;
    // {sku, name, price in cents}: 12'00 is 1200 cents, that is 12.00. The
    // ' is only a digit separator, placed here to look like a price.
    store.save({"mug", "Blue mug", 12'00});
    store.save({"pen", "Black pen", 2'50});
    store.save({"cap", "Red cap", 15'00});

    // Room for two products, each kept for 30 seconds. Every find below
    // goes through `products`, except the checkout line, which reads the
    // store directly.
    shop::CachedProducts products(store, 2, 30s, clock);

    // 1. Read-through: a miss loads from the store; a hit does not.
    show("mug, first read", products.find("mug"), store);
    clock.advance(10s);
    show("mug, 10 s later", products.find("mug"), store);

    // 2. Expiry: 30 s after it was loaded, the copy is too old.
    clock.advance(20s);
    show("mug, 30 s after loading", products.find("mug"), store);

    // 3. A save through the cache is seen at once.
    products.save({"mug", "Blue mug", 10'00});
    show("mug, after a save through the cache", products.find("mug"), store);

    // 4. A change made in the store directly is not seen until expiry.
    store.save({"mug", "Blue mug", 9'00});
    show("mug, after a direct change", products.find("mug"), store);
    show("checkout reads the store", store.find("mug"), store);
    clock.advance(30s);
    show("mug, 30 s later", products.find("mug"), store);

    // 5. Capacity: a third product pushes out the oldest write.
    show("pen", products.find("pen"), store);
    show("cap", products.find("cap"), store);
    show("mug, after pen and cap", products.find("mug"), store);

    // 6. "Not found" is not cached.
    show("hat", products.find("hat"), store);
    show("hat again", products.find("hat"), store);

    const cache::CacheStats stats = products.stats();
    std::cout << "hits " << stats.hits << ", misses " << stats.misses << " (expired "
              << stats.expired << "), evictions " << stats.evictions << '\n';
}
// [/snippet:main]
