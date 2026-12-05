#include "cached_products.hpp"
#include "clock.hpp"
#include "products.hpp"
#include "ttl_cache.hpp"

#include <lld_test.hpp>

#include <chrono>
#include <cstddef>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

using namespace std::chrono_literals;
using cache::ManualClock;
using cache::TtlCache;
using shop::CachedProducts;
using shop::InMemoryStore;
using shop::Product;

// [snippet:ttl-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false. LLD_CHECK_EQ(actual, expected) does the same
// for actual == expected, and prints both values when they differ.
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type of exception. They come from the site's small test header,
// lld_test.hpp. Every test makes its own ManualClock, so time only moves
// when the test says so.

// Sets up: one entry written at 0 s, with a 30 s time to live. Proves
// both sides of the edge: served at 29.999 s, gone at exactly 30 s, and
// removed (not just hidden) once found expired.
LLD_TEST(an_entry_is_served_until_its_time_to_live_ends) {
    ManualClock clock;
    TtlCache<std::string, int> cache(4, 30s, clock);
    cache.put("a", 1);
    clock.advance(29'999ms);  // 29,999 milliseconds; ' separates digits
    // get returns std::optional<int>; comparing it with 1 is true only if
    // it holds a value and that value is 1.
    LLD_CHECK(cache.get("a") == 1);
    clock.advance(1ms);  // exactly 30 s old: expired
    LLD_CHECK(cache.get("a") == std::nullopt);
    // std::size_t{0} gives the 0 the same type as size(), so both sides
    // of the == are the same unsigned type.
    LLD_CHECK_EQ(cache.size(), std::size_t{0});  // the expired entry was removed
    LLD_CHECK_EQ(cache.stats().expired, std::size_t{1});
}

// Proves that put on an existing key resets its deadline: written at 0 s
// and again at 20 s, the entry is still fresh at 40 s (until 50 s).
LLD_TEST(a_new_write_restarts_the_time_to_live) {
    ManualClock clock;
    TtlCache<std::string, int> cache(4, 30s, clock);
    cache.put("a", 1);
    clock.advance(20s);
    cache.put("a", 2);
    clock.advance(20s);  // 40 s after the first write, 20 s after the second
    LLD_CHECK(cache.get("a") == 2);
}
// [/snippet:ttl-tests]

// [snippet:capacity-tests]
// Room for two; a third write evicts the oldest, "a", and only "a".
LLD_TEST(a_full_cache_removes_the_oldest_write) {
    ManualClock clock;
    TtlCache<std::string, int> cache(2, 30s, clock);
    cache.put("a", 1);
    cache.put("b", 2);
    cache.put("c", 3);
    LLD_CHECK(cache.get("a") == std::nullopt);
    LLD_CHECK(cache.get("b") == 2);
    LLD_CHECK(cache.get("c") == 3);
    LLD_CHECK_EQ(cache.stats().evictions, std::size_t{1});
}

// Writing "a" again moves it to the back of the write order (b, then a),
// so writing "c" evicts "b", not "a".
LLD_TEST(rewriting_a_key_makes_it_the_newest) {
    ManualClock clock;
    TtlCache<std::string, int> cache(2, 30s, clock);
    cache.put("a", 1);
    cache.put("b", 2);
    cache.put("a", 10);
    cache.put("c", 3);
    LLD_CHECK(cache.get("a") == 10);
    LLD_CHECK(cache.get("b") == std::nullopt);
}

// The policy is "oldest write", not "least recently used": reading an
// entry does not keep it.
LLD_TEST(reading_an_entry_does_not_keep_it) {
    ManualClock clock;
    TtlCache<std::string, int> cache(2, 30s, clock);
    cache.put("a", 1);
    cache.put("b", 2);
    LLD_CHECK(cache.get("a") == 1);
    cache.put("c", 3);
    LLD_CHECK(cache.get("a") == std::nullopt);
}

// The constructor refuses a capacity of 0 and a time to live of 0 s. The
// extra brackets around each expression are needed because the macro
// would otherwise split its argument at the comma inside
// <std::string, int>.
LLD_TEST(a_cache_needs_room_and_a_positive_time_to_live) {
    ManualClock clock;
    LLD_CHECK_THROWS((TtlCache<std::string, int>(0, 30s, clock)), std::invalid_argument);
    LLD_CHECK_THROWS((TtlCache<std::string, int>(2, 0s, clock)), std::invalid_argument);
}
// [/snippet:capacity-tests]

// [snippet:strong-guarantee-test]
// A value whose copy throws while *fail is true.
// `fail` points at a bool owned by the test, so the test can switch
// failures on and off after values are already in the cache. Its moves
// are noexcept and never fail, which TtlCache requires of a value's move
// assignment. Only its copy constructor can throw.
struct Fragile {
    int number = 0;
    const bool* fail = nullptr;

    Fragile(int n, const bool* f) : number(n), fail(f) {}
    Fragile(const Fragile& other) : number(other.number), fail(other.fail) {
        if (*fail) {
            throw std::runtime_error("copy failed");
        }
    }
    Fragile(Fragile&&) noexcept = default;
    Fragile& operator=(const Fragile& other) = default;
    Fragile& operator=(Fragile&&) noexcept = default;
};

// Sets up: a cache of two holding "a" = 1. Then, with copies failing, it
// tries a new key and an existing key; both throw. Proves that both
// failed puts changed nothing, including the hidden write order.
LLD_TEST(a_put_that_throws_changes_nothing) {
    ManualClock clock;
    bool fail = false;
    TtlCache<std::string, Fragile> cache(2, 30s, clock);
    cache.put("a", Fragile(1, &fail));  // copies work: "a" is stored
    fail = true;                        // from now on, every copy throws
    // A new key: the copy inside Entry{...} throws, so put must undo its
    // push_back of "b" onto the write order.
    LLD_CHECK_THROWS(cache.put("b", Fragile(2, &fail)), std::runtime_error);
    // An existing key: the copy into the local throws before "a" changes.
    LLD_CHECK_THROWS(cache.put("a", Fragile(10, &fail)), std::runtime_error);
    fail = false;  // copies work again, so get can copy "a" out
    LLD_CHECK_EQ(cache.size(), std::size_t{1});
    const std::optional<Fragile> kept = cache.get("a");
    LLD_CHECK(kept && kept->number == 1);
    // The failed new key left nothing behind in the write order either:
    // three more writes evict "a", then "c", and nothing else.
    cache.put("c", Fragile(3, &fail));
    cache.put("d", Fragile(4, &fail));
    cache.put("e", Fragile(5, &fail));
    // An empty optional converts to false, a full one to true.
    LLD_CHECK(!cache.get("c"));
    LLD_CHECK(cache.get("d") && cache.get("e"));
    LLD_CHECK_EQ(cache.stats().evictions, std::size_t{2});
}
// [/snippet:strong-guarantee-test]

namespace {

// A source that runs an action in the middle of its next find, after
// reading the product: a stand-in for another thread's save landing
// while a slow load is under way.
class InterruptedSource final : public shop::ProductSource {
public:
    explicit InterruptedSource(InMemoryStore& store) : store_(&store) {}

    std::function<void()> during_next_find;

    [[nodiscard]] std::optional<Product> find(const std::string& sku) override {
        std::optional<Product> read = store_->find(sku);
        if (during_next_find) {
            // std::exchange empties the member and hands back the old
            // action, which is then called: the action runs once only.
            std::exchange(during_next_find, nullptr)();
        }
        return read;
    }
    void save(const Product& product) override { store_->save(product); }

private:
    InMemoryStore* store_;
};

// A source whose save always fails.
class BrokenSaves final : public shop::ProductSource {
public:
    explicit BrokenSaves(InMemoryStore& store) : store_(&store) {}

    [[nodiscard]] std::optional<Product> find(const std::string& sku) override {
        return store_->find(sku);
    }
    void save(const Product&) override { throw std::runtime_error("database unavailable"); }

private:
    InMemoryStore* store_;
};

// The price the source has for sku, or nullopt if it has no such product.
std::optional<long long> price(shop::ProductSource& source, const std::string& sku) {
    const std::optional<Product> product = source.find(sku);
    return product ? std::optional<long long>(product->price_cents) : std::nullopt;
}

}  // namespace

// [snippet:proxy-tests]
// These tests use the real proxy over an InMemoryStore, whose reads()
// counts how often the store was asked. price(source, sku), a helper
// defined earlier in this file, returns the price of the product found, or an empty
// optional if there is none.

// Two finds of the same sku within the time to live: one store read.
// find is [[nodiscard]], so static_cast<void>(...) says the result is
// ignored on purpose.
LLD_TEST(a_hit_does_not_reach_the_source) {
    ManualClock clock;
    InMemoryStore store;
    store.save({"mug", "Blue mug", 12'00});
    CachedProducts products(store, 4, 30s, clock);
    static_cast<void>(products.find("mug"));
    static_cast<void>(products.find("mug"));
    LLD_CHECK_EQ(store.reads(), 1);
}

// The mug is cached at 12.00; a save through the proxy removes that copy,
// so the very next read loads 10.00, with no wait for the time to live.
LLD_TEST(a_save_through_the_proxy_is_seen_at_once) {
    ManualClock clock;
    InMemoryStore store;
    store.save({"mug", "Blue mug", 12'00});
    CachedProducts products(store, 4, 30s, clock);
    static_cast<void>(products.find("mug"));
    products.save({"mug", "Blue mug", 10'00});
    LLD_CHECK(price(products, "mug") == 10'00);
}

// A change written to the store directly bypasses the proxy: the old
// 12.00 is served until the copy is 30 s old, and then 9.00 is loaded.
LLD_TEST(a_direct_change_to_the_source_is_seen_after_the_time_to_live) {
    ManualClock clock;
    InMemoryStore store;
    store.save({"mug", "Blue mug", 12'00});
    CachedProducts products(store, 4, 30s, clock);
    static_cast<void>(products.find("mug"));
    store.save({"mug", "Blue mug", 9'00});
    LLD_CHECK(price(products, "mug") == 12'00);  // stale, as documented
    clock.advance(30s);
    LLD_CHECK(price(products, "mug") == 9'00);
}

// A miss for a sku the store does not have is not remembered: once the
// hat is added, the next read finds it at once.
LLD_TEST(not_found_is_not_cached) {
    ManualClock clock;
    InMemoryStore store;
    CachedProducts products(store, 4, 30s, clock);
    LLD_CHECK(products.find("hat") == std::nullopt);
    store.save({"hat", "Green hat", 20'00});
    LLD_CHECK(price(products, "hat") == 20'00);  // found at once
}

// BrokenSaves (defined earlier in this file) passes reads to the store but throws on
// every save. The failed save must leave the cached 12.00 in place,
// because the store still has 12.00: the next read is a hit.
LLD_TEST(a_failed_save_keeps_the_cached_copy) {
    ManualClock clock;
    InMemoryStore store;
    store.save({"mug", "Blue mug", 12'00});
    BrokenSaves source(store);
    CachedProducts products(source, 4, 30s, clock);
    static_cast<void>(products.find("mug"));
    LLD_CHECK_THROWS(products.save({"mug", "Blue mug", 10'00}), std::runtime_error);
    LLD_CHECK(price(products, "mug") == 12'00);  // still what the store has
    LLD_CHECK_EQ(store.reads(), 1);                          // and still cached
}
// [/snippet:proxy-tests]

// [snippet:race-test]
LLD_TEST(a_save_during_a_load_keeps_the_old_product_out_of_the_cache) {
    ManualClock clock;
    InMemoryStore store;
    store.save({"mug", "Blue mug", 12'00});
    // InterruptedSource (defined earlier in this file) reads the store, then runs
    // during_next_find once, before it returns what it read.
    InterruptedSource source(store);
    CachedProducts products(source, 4, 30s, clock);
    // The action: a lambda that saves 10.00 through the proxy. [&] lets
    // it use `products` by reference. It runs in the middle of the first
    // load, after 12.00 has been read: the race, on one thread.
    source.during_next_find = [&] { products.save({"mug", "Blue mug", 10'00}); };

    // This load read 12.00, then the save replaced it.
    LLD_CHECK(price(products, "mug") == 12'00);
    // The old product was not kept, so the next read loads the new one.
    LLD_CHECK(price(products, "mug") == 10'00);
}
// [/snippet:race-test]
