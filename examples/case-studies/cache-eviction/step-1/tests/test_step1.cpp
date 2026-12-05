// Step 1: a bounded cache with LRU, LFU, and FIFO eviction policies.
// Tests are named after the acceptance criteria on the CS-05 page.

#include <algorithm>
#include <cstddef>
#include <map>
#include <memory>
#include <new>
#include <optional>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "cache.hpp"
#include "lld_test.hpp"
#include "make_policy.hpp"

using namespace evict;

namespace {

using Pages = Cache<std::string, std::string>;

Pages make_cache(std::size_t capacity, PolicyKind kind) {
    return Pages(capacity, make_policy<std::string>(kind));
}

// [snippet:checked-policy]
// Wraps a real policy and records every break of the contract the cache
// promised to keep: inserting a key that is tracked, using or erasing
// one that is not, asking for a victim when nothing is tracked. The
// tests read the count of breaks after each run.
//
// It is a policy itself, so the cache cannot tell it from a real one. It
// owns the real policy and passes every call on to it, after checking
// the call against tracked_, its own set of the keys the real policy
// should be tracking. breaks_ is a reference to an int owned by the test,
// so the test can read the count while the cache owns this object. That
// int must outlive the cache.
template <typename K>
class CheckedPolicy final : public EvictionPolicy<K> {
public:
    CheckedPolicy(std::unique_ptr<EvictionPolicy<K>> real, int& breaks)
        : real_(std::move(real)), breaks_(breaks) {}

    // Each member: count a break if the call breaks the contract, then do
    // what the real policy does, then keep tracked_ in step with it.
    void on_insert(const K& key) override {
        if (tracked_.contains(key)) ++breaks_;
        real_->on_insert(key);
        tracked_.insert(key);
    }
    void on_access(const K& key) override {
        if (!tracked_.contains(key)) ++breaks_;
        real_->on_access(key);
    }
    void on_erase(const K& key) noexcept override {
        // std::set::erase returns how many keys it removed: 1 if the key
        // was tracked, 0 if not (a break).
        if (tracked_.erase(key) != 1) ++breaks_;
        real_->on_erase(key);
    }
    // victim is const, yet it adds to breaks_: const stops this object's
    // own members changing, and breaks_ is only a reference to an int that
    // lives elsewhere, so the int itself may change.
    [[nodiscard]] const K& victim() const noexcept override {
        if (tracked_.empty()) ++breaks_;
        return real_->victim();
    }
    [[nodiscard]] std::size_t size() const noexcept override { return real_->size(); }

private:
    std::unique_ptr<EvictionPolicy<K>> real_;
    std::set<K> tracked_;
    int& breaks_;
};
// [/snippet:checked-policy]

// [snippet:model]
// The simplest thing that could be right: every entry remembers when it
// was inserted, when it was last used, and how often, and the victim is
// found by looking at all of them. O(n), but easy to check by eye. The
// real policies must choose exactly the same victims.
//
// Time is a counter, tick_, that goes up by one for every insert and use,
// so "earlier" simply means "a smaller tick". Keys and values are ints.
class Model {
public:
    Model(std::size_t capacity, PolicyKind kind) : capacity_(capacity), kind_(kind) {}

    // Same behaviour as Cache::get: a hit is a use.
    std::optional<int> get(int key) {
        const auto found = entries_.find(key);
        if (found == entries_.end()) return std::nullopt;
        use(found->second);
        return found->second.value;
    }

    // Same behaviour as Cache::put: an overwrite is a use and never
    // evicts; a new key into a full model evicts first, so the new key can
    // never be chosen. A new entry starts with one use, and its last use
    // and its insert both at the new tick.
    std::optional<int> put(int key, int value) {
        if (const auto found = entries_.find(key); found != entries_.end()) {
            found->second.value = value;
            use(found->second);
            return std::nullopt;
        }
        std::optional<int> victim;
        if (entries_.size() == capacity_) {
            victim = choose_victim();
            entries_.erase(*victim);
        }
        ++tick_;
        entries_[key] = Info{value, 1, tick_, tick_};  // value, uses, last_use, inserted
        return victim;
    }

    bool erase(int key) { return entries_.erase(key) == 1; }
    [[nodiscard]] std::size_t size() const { return entries_.size(); }

private:
    struct Info {
        int value;
        std::size_t uses;
        std::size_t last_use;
        std::size_t inserted;
    };

    // ++tick_ adds one first, then gives the new value, so every use gets
    // a tick no other insert or use has.
    void use(Info& info) {
        ++info.uses;
        info.last_use = ++tick_;
    }

    // Looks at every entry and keeps the one that should go first.
    // first(a, b) answers "should a go before b?" under this model's
    // policy. The lambda captures `this` so it can read kind_.
    //   LRU:  the older last use goes first.
    //   FIFO: the older insert goes first.
    //   LFU:  fewer uses goes first; for equal uses, the older last use.
    // Ticks are never equal, so there is never a tie to break further.
    // The final `return false` is never reached; it keeps the compiler
    // sure that the lambda returns on every path.
    [[nodiscard]] int choose_victim() const {
        const auto first = [this](const Info& a, const Info& b) {
            switch (kind_) {
                case PolicyKind::lru: return a.last_use < b.last_use;
                case PolicyKind::fifo: return a.inserted < b.inserted;
                case PolicyKind::lfu:
                    return a.uses != b.uses ? a.uses < b.uses : a.last_use < b.last_use;
            }
            return false;
        };
        // Start with any entry as the best so far, and replace it whenever
        // another one should go before it. Called only when the model is
        // full, so entries_ is not empty and begin() is a real entry.
        auto best = entries_.begin();
        for (auto it = entries_.begin(); it != entries_.end(); ++it) {
            if (first(it->second, best->second)) best = it;
        }
        return best->first;  // the key
    }

    std::size_t capacity_;
    PolicyKind kind_;
    std::map<int, Info> entries_;
    std::size_t tick_ = 0;
};
// [/snippet:model]

// A policy that throws on the next insert or access when told to, as a
// policy that runs out of memory would.
class FlakyPolicy final : public EvictionPolicy<std::string> {
public:
    bool fail_insert = false;
    bool fail_access = false;

    void on_insert(const std::string& key) override {
        if (fail_insert) throw std::bad_alloc();
        real_.on_insert(key);
    }
    void on_access(const std::string& key) override {
        if (fail_access) throw std::bad_alloc();
        real_.on_access(key);
    }
    void on_erase(const std::string& key) noexcept override { real_.on_erase(key); }
    [[nodiscard]] const std::string& victim() const noexcept override { return real_.victim(); }
    [[nodiscard]] std::size_t size() const noexcept override { return real_.size(); }

private:
    LruPolicy<std::string> real_;
};

// A value whose copy throws when told to.
struct Fragile {
    static inline bool fail_copy = false;
    int n = 0;

    explicit Fragile(int value) : n(value) {}
    Fragile(const Fragile& other) : n(other.n) {
        if (fail_copy) throw std::runtime_error("copy failed");
    }
    Fragile(Fragile&&) noexcept = default;
    Fragile& operator=(const Fragile&) = default;
    Fragile& operator=(Fragile&&) noexcept = default;
    ~Fragile() = default;
};

}  // namespace

// [snippet:basic-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) does the same
// for actual == expected and prints both values when they differ. They
// come from the site's small test header, lld_test.hpp. Each test builds
// its own small cache with make_cache(capacity, policy).
//
// A put then a get of the same key gives back the value, and a put of a
// new key into a cache with room evicts nothing (has_value() is false).
LLD_TEST(ac_1_1_get_returns_what_was_put) {
    Pages pages = make_cache(2, PolicyKind::lru);
    LLD_CHECK(!pages.put("home", "<h1>home</h1>").has_value());
    LLD_CHECK(pages.get("home") == std::optional<std::string>("<h1>home</h1>"));
    LLD_CHECK_EQ(pages.size(), std::size_t{1});
}

// A get from an empty cache misses. CacheStats{0, 1, 0} is hits 0,
// misses 1, evictions 0. The extra brackets keep the macro from reading
// the commas inside the braces as separate macro arguments.
LLD_TEST(ac_1_2_a_miss_returns_nothing_and_is_counted) {
    Pages pages = make_cache(2, PolicyKind::lru);
    LLD_CHECK(!pages.get("home").has_value());
    LLD_CHECK(pages.stats() == (CacheStats{0, 1, 0}));
}

// The cache is full (2 of 2) when home is written again. That is an
// overwrite, not a new key, so nothing is evicted and cart stays.
LLD_TEST(ac_1_3_an_overwrite_replaces_the_value_and_never_evicts) {
    Pages pages = make_cache(2, PolicyKind::lru);
    pages.put("home", "v1");
    pages.put("cart", "v1");
    LLD_CHECK(!pages.put("home", "v2").has_value());  // full, but not a new key
    LLD_CHECK(pages.get("home") == std::optional<std::string>("v2"));
    LLD_CHECK(pages.contains("cart"));
    LLD_CHECK_EQ(pages.stats().evictions, std::size_t{0});
}

// erase returns true the first time and false the second, and does not
// count as an eviction. Run under LFU, whose on_erase also removes the
// emptied bucket, and the invariants are checked after.
LLD_TEST(ac_1_4_erase_removes_and_is_not_an_eviction) {
    Pages pages = make_cache(2, PolicyKind::lfu);
    pages.put("home", "v1");
    LLD_CHECK(pages.erase("home"));
    LLD_CHECK(!pages.erase("home"));
    LLD_CHECK(!pages.contains("home"));
    LLD_CHECK_EQ(pages.stats().evictions, std::size_t{0});
    LLD_CHECK(pages.invariants_hold());
}
// [/snippet:basic-tests]

// [snippet:policy-tests]
// Each test fills a small cache, uses some keys, and checks which key the
// next new put evicts: put returns it.
//
// LRU, no reads: home is the oldest, so it goes when deals arrives.
LLD_TEST(ac_2_1_lru_evicts_the_least_recently_used) {
    Pages pages = make_cache(2, PolicyKind::lru);
    pages.put("home", "v");
    pages.put("cart", "v");
    LLD_CHECK(pages.put("deals", "v") == std::optional<std::string>("home"));
    LLD_CHECK_EQ(pages.stats().evictions, std::size_t{1});
}

// Reading home makes cart the least recently used, so cart goes.
LLD_TEST(ac_2_2_under_lru_a_get_protects_a_key) {
    Pages pages = make_cache(2, PolicyKind::lru);
    pages.put("home", "v");
    pages.put("cart", "v");
    static_cast<void>(pages.get("home"));
    LLD_CHECK(pages.put("deals", "v") == std::optional<std::string>("cart"));
}

// The same as ac_2_1 with a contains of home first. home still goes, so
// contains did not count as a use; and the stats show no hit or miss.
LLD_TEST(ac_2_3_contains_does_not_count_as_a_use) {
    Pages pages = make_cache(2, PolicyKind::lru);
    pages.put("home", "v");
    pages.put("cart", "v");
    LLD_CHECK(pages.contains("home"));
    LLD_CHECK(pages.put("deals", "v") == std::optional<std::string>("home"));
    LLD_CHECK(pages.stats() == (CacheStats{0, 0, 1}));
}

// FIFO: a read and an overwrite of home do not save it. It arrived
// first, so it goes first.
LLD_TEST(ac_3_1_fifo_ignores_uses) {
    Pages pages = make_cache(2, PolicyKind::fifo);
    pages.put("home", "v");
    pages.put("cart", "v");
    static_cast<void>(pages.get("home"));
    pages.put("home", "v2");
    LLD_CHECK(pages.put("deals", "v") == std::optional<std::string>("home"));
}

// LFU: home has 3 uses (put and two gets), cart 2 (put and one get). cart
// goes, although it was used more recently: under LFU the count wins.
LLD_TEST(ac_3_2_lfu_evicts_the_key_used_least_often) {
    Pages pages = make_cache(2, PolicyKind::lfu);
    pages.put("home", "v");
    pages.put("cart", "v");
    static_cast<void>(pages.get("home"));
    static_cast<void>(pages.get("home"));
    static_cast<void>(pages.get("cart"));  // cart is now the most recent
    LLD_CHECK(pages.put("deals", "v") == std::optional<std::string>("cart"));
}

// LFU tie: all three keys reach 2 uses, in the order cart, home, deals.
// The one whose last use is oldest, cart, goes.
LLD_TEST(ac_3_3_lfu_breaks_a_tie_by_least_recent_use) {
    Pages pages = make_cache(3, PolicyKind::lfu);
    pages.put("home", "v");
    pages.put("cart", "v");
    pages.put("deals", "v");
    static_cast<void>(pages.get("cart"));
    static_cast<void>(pages.get("home"));  // home and cart: 2 uses each, cart first
    static_cast<void>(pages.get("deals")); // deals: 2 uses, most recent
    LLD_CHECK(pages.put("help", "v") == std::optional<std::string>("cart"));
}

// The case the flawed "add, then evict" put gets wrong. Both old keys
// have 2 uses, and the new key would have 1, the lowest. The victim must
// still be an old key: home, whose last use is older than cart's.
LLD_TEST(ac_3_4_the_key_being_added_is_never_its_own_victim) {
    Pages pages = make_cache(2, PolicyKind::lfu);
    pages.put("home", "v");
    pages.put("cart", "v");
    static_cast<void>(pages.get("home"));
    static_cast<void>(pages.get("cart"));  // both have 2 uses; a new key has 1
    LLD_CHECK(pages.put("deals", "v") == std::optional<std::string>("home"));
    LLD_CHECK(pages.contains("deals"));
}

// An overwrite is a use. Under LRU, rewriting home makes cart the oldest.
// Under LFU, the overwrites give home 2 uses and cart 3, so home goes.
LLD_TEST(ac_3_5_an_overwrite_counts_as_a_use) {
    Pages lru = make_cache(2, PolicyKind::lru);
    lru.put("home", "v");
    lru.put("cart", "v");
    lru.put("home", "v2");
    LLD_CHECK(lru.put("deals", "v") == std::optional<std::string>("cart"));

    Pages lfu = make_cache(2, PolicyKind::lfu);
    lfu.put("home", "v");
    lfu.put("cart", "v");
    lfu.put("home", "v2");
    lfu.put("cart", "v2");
    lfu.put("cart", "v3");  // cart: 3 uses, home: 2
    LLD_CHECK(lfu.put("deals", "v") == std::optional<std::string>("home"));
}

// Each name gives a working policy (in a cache of 1, the second key
// evicts the first under every policy), and an unknown name throws.
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type; policy_kind is [[nodiscard]], so its unused result is cast
// to void.
LLD_TEST(ac_3_6_a_policy_is_chosen_by_name) {
    for (const char* name : {"lru", "lfu", "fifo"}) {
        Pages pages(1, make_policy<std::string>(policy_kind(name)));
        pages.put("home", "v");
        LLD_CHECK(pages.put("cart", "v") == std::optional<std::string>("home"));
    }
    LLD_CHECK_THROWS(static_cast<void>(policy_kind("random")), std::invalid_argument);
}
// [/snippet:policy-tests]

LLD_TEST(ac_4_1_a_cache_of_one_keeps_only_the_latest_key) {
    for (const PolicyKind kind : {PolicyKind::lru, PolicyKind::lfu, PolicyKind::fifo}) {
        Pages pages = make_cache(1, kind);
        pages.put("home", "v");
        static_cast<void>(pages.get("home"));
        LLD_CHECK(pages.put("cart", "v") == std::optional<std::string>("home"));
        LLD_CHECK(pages.get("cart") == std::optional<std::string>("v"));
        LLD_CHECK(pages.invariants_hold());
    }
}

LLD_TEST(ac_4_2_a_cache_needs_room_and_a_policy) {
    LLD_CHECK_THROWS(make_cache(0, PolicyKind::lru), std::invalid_argument);
    LLD_CHECK_THROWS(Pages(2, nullptr), std::invalid_argument);
}

LLD_TEST(ac_5_1_stats_count_hits_misses_and_evictions) {
    Pages pages = make_cache(1, PolicyKind::lru);
    pages.put("home", "v");
    static_cast<void>(pages.get("home"));
    static_cast<void>(pages.get("cart"));
    pages.put("cart", "v");
    pages.erase("cart");
    LLD_CHECK(pages.stats() == (CacheStats{1, 1, 1}));
}

LLD_TEST(ac_5_2_get_returns_a_copy_that_outlives_the_entry) {
    Pages pages = make_cache(1, PolicyKind::lru);
    pages.put("home", "<h1>home</h1>");
    const std::optional<std::string> page = pages.get("home");
    pages.put("cart", "v");  // evicts home
    LLD_CHECK(page == std::optional<std::string>("<h1>home</h1>"));
}

// [snippet:failure-tests]
// FlakyPolicy (defined above, not shown) is an LruPolicy that throws
// std::bad_alloc from on_insert while fail_insert is true, and from
// on_access while fail_access is true. Fragile is a value whose copy
// throws std::runtime_error while Fragile::fail_copy is true.
//
// A put of a new key into a full cache, whose on_insert fails, must leave
// both old keys, add nothing, and count no eviction. Once the policy
// works again, the same put evicts home as usual.
LLD_TEST(ac_6_1_a_failed_insert_evicts_nothing) {
    // The cache will own the policy, but the test needs to flip its
    // switches. So it keeps a plain reference, taken before the
    // unique_ptr is moved into the cache. The object itself stays where
    // it is on the heap, and the cache keeps it alive for the whole test,
    // so the reference stays valid. owner is empty after the move.
    auto owner = std::make_unique<FlakyPolicy>();
    FlakyPolicy& policy = *owner;
    Pages pages(2, std::move(owner));
    pages.put("home", "v");
    pages.put("cart", "v");
    policy.fail_insert = true;
    LLD_CHECK_THROWS(pages.put("deals", "v"), std::bad_alloc);
    LLD_CHECK(pages.contains("home"));
    LLD_CHECK(pages.contains("cart"));
    LLD_CHECK(!pages.contains("deals"));
    LLD_CHECK(pages.stats() == (CacheStats{0, 0, 0}));
    LLD_CHECK(pages.invariants_hold());
    policy.fail_insert = false;
    LLD_CHECK(pages.put("deals", "v") == std::optional<std::string>("home"));
}

// on_access fails. The overwrite throws before the new value is stored,
// and the get throws after its copy but before counting the hit, so
// neither leaves a trace: no hit is counted, and home still holds v1.
LLD_TEST(ac_6_2_a_failed_access_leaves_the_old_value) {
    auto owner = std::make_unique<FlakyPolicy>();
    FlakyPolicy& policy = *owner;
    Pages pages(2, std::move(owner));
    pages.put("home", "v1");
    policy.fail_access = true;
    LLD_CHECK_THROWS(pages.put("home", "v2"), std::bad_alloc);
    LLD_CHECK_THROWS(static_cast<void>(pages.get("home")), std::bad_alloc);
    LLD_CHECK(pages.stats() == (CacheStats{0, 0, 0}));
    policy.fail_access = false;
    LLD_CHECK(pages.get("home") == std::optional<std::string>("v1"));
}

// The copy of the value inside get fails. get copies before it tells the
// policy, so home was not used: it is still the least recently used, and
// it is the one evicted when deals arrives.
LLD_TEST(ac_6_3_a_failed_copy_is_not_a_use) {
    Cache<std::string, Fragile> cache(2, make_policy<std::string>(PolicyKind::lru));
    cache.put("home", Fragile(1));
    cache.put("cart", Fragile(2));
    Fragile::fail_copy = true;
    LLD_CHECK_THROWS(static_cast<void>(cache.get("home")), std::runtime_error);
    Fragile::fail_copy = false;
    LLD_CHECK(cache.stats() == (CacheStats{0, 0, 0}));
    // home was not used, so it is still the least recently used
    LLD_CHECK(cache.put("deals", Fragile(3)) == std::optional<std::string>("home"));
}
// [/snippet:failure-tests]

// [snippet:model-test]
// 20,000 random operations per policy on a cache of 5 and 12 keys, with
// a fixed seed so a failure can be repeated. After every operation the
// cache must agree with the model, the invariants must hold, and the
// cache must not have broken the policy contract.
LLD_TEST(inv_every_policy_matches_the_model) {
    for (const PolicyKind kind : {PolicyKind::lru, PolicyKind::lfu, PolicyKind::fifo}) {
        // Declared before the cache, so it outlives the CheckedPolicy that
        // holds a reference to it.
        int breaks = 0;
        // The real policy for this kind, wrapped in a CheckedPolicy, owned
        // by the cache. The model gets the same capacity and kind.
        Cache<int, int> cache(5, std::make_unique<CheckedPolicy<int>>(make_policy<int>(kind), breaks));
        Model model(5, kind);
        std::mt19937 random(2026);  // the engine's output is fixed by the standard
        int disagreements = 0;
        for (int step = 0; step < 20'000; ++step) {
            // random() gives the next number; % 12 turns it into a key from
            // 0 to 11, and % 10 into a number from 0 to 9 that picks the
            // operation: 0-4 get (half), 5-8 put (four in ten), 9 erase.
            const int key = static_cast<int>(random() % 12);
            const unsigned op = random() % 10;
            // The cache and the model get the same call; their results are
            // compared (std::optional values compare equal when both are
            // empty, or both hold equal values). The put value is the
            // step number, so a stale value would show.
            if (op < 5) {
                if (cache.get(key) != model.get(key)) ++disagreements;
            } else if (op < 9) {
                if (cache.put(key, step) != model.put(key, step)) ++disagreements;
            } else {
                if (cache.erase(key) != model.erase(key)) ++disagreements;
            }
            if (cache.size() != model.size() || !cache.invariants_hold()) ++disagreements;
        }
        LLD_CHECK_EQ(disagreements, 0);
        LLD_CHECK_EQ(breaks, 0);
        LLD_CHECK(cache.stats().evictions > 1000);  // the run really did evict
    }
}
// [/snippet:model-test]
