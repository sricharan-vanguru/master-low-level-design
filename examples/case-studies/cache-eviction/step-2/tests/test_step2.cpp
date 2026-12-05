// Step 2: the step 1 tests, rerun with a clock, then entries that expire
// and a cache shared by many threads. Tests are named after the
// acceptance criteria on the CS-05 page.

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <map>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "cache.hpp"
#include "lld_test.hpp"
#include "make_policy.hpp"
#include "synchronized_cache.hpp"

using namespace evict;
using namespace std::chrono_literals;

namespace {

using Pages = Cache<std::string, std::string>;

// A clock that is never moved: for the tests where time does not matter.
// Reading it from many threads at once is safe, since nothing writes it.
const ManualClock still_clock;

Pages make_cache(std::size_t capacity, PolicyKind kind, const Clock& clock = still_clock) {
    return Pages(capacity, make_policy<std::string>(kind), clock);
}

// [snippet:checked-policy]
// Wraps a real policy and records every break of the contract the cache
// promised to keep: inserting a key that is tracked, using or erasing
// one that is not, asking for a victim when nothing is tracked. The
// tests read the count of breaks after each run.
template <typename K>
class CheckedPolicy final : public EvictionPolicy<K> {
public:
    CheckedPolicy(std::unique_ptr<EvictionPolicy<K>> real, int& breaks)
        : real_(std::move(real)), breaks_(breaks) {}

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
        if (tracked_.erase(key) != 1) ++breaks_;
        real_->on_erase(key);
    }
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
// was inserted, when it was last used, how often, and when it expires,
// and the victim is found by looking at all of them. O(n), but easy to
// check by eye. The model keeps its own time, moved with the test clock.
class Model {
public:
    Model(std::size_t capacity, PolicyKind kind) : capacity_(capacity), kind_(kind) {}

    void advance(long ms) { now_ += ms; }

    std::optional<int> get(int key) {
        const auto found = entries_.find(key);
        if (found == entries_.end()) return std::nullopt;
        if (expired(found->second)) {
            entries_.erase(found);
            return std::nullopt;
        }
        use(found->second);
        return found->second.value;
    }

    std::optional<int> put(int key, int value, std::optional<long> ttl = std::nullopt) {
        std::erase_if(entries_, [this](const auto& entry) { return expired(entry.second); });
        const std::optional<long> deadline = ttl ? std::optional<long>(now_ + *ttl) : std::nullopt;
        if (const auto found = entries_.find(key); found != entries_.end()) {
            found->second.value = value;
            found->second.deadline = deadline;
            use(found->second);
            return std::nullopt;
        }
        std::optional<int> victim;
        if (entries_.size() == capacity_) {
            victim = choose_victim();
            entries_.erase(*victim);
        }
        ++tick_;
        entries_[key] = Info{value, 1, tick_, tick_, deadline};
        return victim;
    }

    bool erase(int key) { return entries_.erase(key) == 1; }
    [[nodiscard]] bool contains(int key) const {
        const auto found = entries_.find(key);
        return found != entries_.end() && !expired(found->second);
    }
    [[nodiscard]] std::size_t size() const { return entries_.size(); }

private:
    struct Info {
        int value;
        std::size_t uses;
        std::size_t last_use;
        std::size_t inserted;
        std::optional<long> deadline;
    };

    [[nodiscard]] bool expired(const Info& info) const { return info.deadline && *info.deadline <= now_; }

    void use(Info& info) {
        ++info.uses;
        info.last_use = ++tick_;
    }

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
        auto best = entries_.begin();
        for (auto it = entries_.begin(); it != entries_.end(); ++it) {
            if (first(it->second, best->second)) best = it;
        }
        return best->first;
    }

    std::size_t capacity_;
    PolicyKind kind_;
    std::map<int, Info> entries_;
    std::size_t tick_ = 0;
    long now_ = 0;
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

// Holds every thread that enters until the test opens it, so the test,
// not the scheduler, decides when a load finishes.
class Gate {
public:
    void enter_and_wait() {
        std::unique_lock lock(mutex_);
        ++entered_;
        changed_.notify_all();
        changed_.wait(lock, [this] { return open_; });
    }
    void wait_until_entered(int count) {
        std::unique_lock lock(mutex_);
        changed_.wait(lock, [&] { return entered_ >= count; });
    }
    void open() {
        const std::lock_guard lock(mutex_);
        open_ = true;
        changed_.notify_all();  // under the lock: see the CS-04 GateSink
    }

private:
    std::mutex mutex_;
    std::condition_variable changed_;
    int entered_ = 0;
    bool open_ = false;
};

}  // namespace

// [snippet:basic-tests]
LLD_TEST(ac_1_1_get_returns_what_was_put) {
    Pages pages = make_cache(2, PolicyKind::lru);
    LLD_CHECK(!pages.put("home", "<h1>home</h1>").has_value());
    LLD_CHECK(pages.get("home") == std::optional<std::string>("<h1>home</h1>"));
    LLD_CHECK_EQ(pages.size(), std::size_t{1});
}

LLD_TEST(ac_1_2_a_miss_returns_nothing_and_is_counted) {
    Pages pages = make_cache(2, PolicyKind::lru);
    LLD_CHECK(!pages.get("home").has_value());
    LLD_CHECK(pages.stats() == (CacheStats{0, 1, 0}));
}

LLD_TEST(ac_1_3_an_overwrite_replaces_the_value_and_never_evicts) {
    Pages pages = make_cache(2, PolicyKind::lru);
    pages.put("home", "v1");
    pages.put("cart", "v1");
    LLD_CHECK(!pages.put("home", "v2").has_value());  // full, but not a new key
    LLD_CHECK(pages.get("home") == std::optional<std::string>("v2"));
    LLD_CHECK(pages.contains("cart"));
    LLD_CHECK_EQ(pages.stats().evictions, std::size_t{0});
}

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
LLD_TEST(ac_2_1_lru_evicts_the_least_recently_used) {
    Pages pages = make_cache(2, PolicyKind::lru);
    pages.put("home", "v");
    pages.put("cart", "v");
    LLD_CHECK(pages.put("deals", "v") == std::optional<std::string>("home"));
    LLD_CHECK_EQ(pages.stats().evictions, std::size_t{1});
}

LLD_TEST(ac_2_2_under_lru_a_get_protects_a_key) {
    Pages pages = make_cache(2, PolicyKind::lru);
    pages.put("home", "v");
    pages.put("cart", "v");
    static_cast<void>(pages.get("home"));
    LLD_CHECK(pages.put("deals", "v") == std::optional<std::string>("cart"));
}

LLD_TEST(ac_2_3_contains_does_not_count_as_a_use) {
    Pages pages = make_cache(2, PolicyKind::lru);
    pages.put("home", "v");
    pages.put("cart", "v");
    LLD_CHECK(pages.contains("home"));
    LLD_CHECK(pages.put("deals", "v") == std::optional<std::string>("home"));
    LLD_CHECK(pages.stats() == (CacheStats{0, 0, 1}));
}

LLD_TEST(ac_3_1_fifo_ignores_uses) {
    Pages pages = make_cache(2, PolicyKind::fifo);
    pages.put("home", "v");
    pages.put("cart", "v");
    static_cast<void>(pages.get("home"));
    pages.put("home", "v2");
    LLD_CHECK(pages.put("deals", "v") == std::optional<std::string>("home"));
}

LLD_TEST(ac_3_2_lfu_evicts_the_key_used_least_often) {
    Pages pages = make_cache(2, PolicyKind::lfu);
    pages.put("home", "v");
    pages.put("cart", "v");
    static_cast<void>(pages.get("home"));
    static_cast<void>(pages.get("home"));
    static_cast<void>(pages.get("cart"));  // cart is now the most recent
    LLD_CHECK(pages.put("deals", "v") == std::optional<std::string>("cart"));
}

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

LLD_TEST(ac_3_4_the_key_being_added_is_never_its_own_victim) {
    Pages pages = make_cache(2, PolicyKind::lfu);
    pages.put("home", "v");
    pages.put("cart", "v");
    static_cast<void>(pages.get("home"));
    static_cast<void>(pages.get("cart"));  // both have 2 uses; a new key has 1
    LLD_CHECK(pages.put("deals", "v") == std::optional<std::string>("home"));
    LLD_CHECK(pages.contains("deals"));
}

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

LLD_TEST(ac_3_6_a_policy_is_chosen_by_name) {
    for (const char* name : {"lru", "lfu", "fifo"}) {
        Pages pages(1, make_policy<std::string>(policy_kind(name)), still_clock);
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
    LLD_CHECK_THROWS(Pages(2, nullptr, still_clock), std::invalid_argument);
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
LLD_TEST(ac_6_1_a_failed_insert_evicts_nothing) {
    auto owner = std::make_unique<FlakyPolicy>();
    FlakyPolicy& policy = *owner;
    Pages pages(2, std::move(owner), still_clock);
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

LLD_TEST(ac_6_2_a_failed_access_leaves_the_old_value) {
    auto owner = std::make_unique<FlakyPolicy>();
    FlakyPolicy& policy = *owner;
    Pages pages(2, std::move(owner), still_clock);
    pages.put("home", "v1");
    policy.fail_access = true;
    LLD_CHECK_THROWS(pages.put("home", "v2"), std::bad_alloc);
    LLD_CHECK_THROWS(static_cast<void>(pages.get("home")), std::bad_alloc);
    LLD_CHECK(pages.stats() == (CacheStats{0, 0, 0}));
    policy.fail_access = false;
    LLD_CHECK(pages.get("home") == std::optional<std::string>("v1"));
}

LLD_TEST(ac_6_3_a_failed_copy_is_not_a_use) {
    Cache<std::string, Fragile> cache(2, make_policy<std::string>(PolicyKind::lru), still_clock);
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
        int breaks = 0;
        Cache<int, int> cache(5, std::make_unique<CheckedPolicy<int>>(make_policy<int>(kind), breaks),
                              still_clock);
        Model model(5, kind);
        std::mt19937 random(2026);  // the engine's output is fixed by the standard
        int disagreements = 0;
        for (int step = 0; step < 20'000; ++step) {
            const int key = static_cast<int>(random() % 12);
            const unsigned op = random() % 10;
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

// [snippet:ttl-tests]
// Each test makes its own ManualClock, declared before the cache so that
// it outlives it, and moves time with advance. make_cache(capacity,
// policy, clock) builds the cache; without a clock it uses still_clock, a
// ManualClock that is never moved. CacheStats{hits, misses, evictions,
// expirations}.
//
// The deadline is at 100 ms. At 99 ms the entry is returned; at exactly
// 100 ms it is gone, and that get counts a miss and an expiration and
// removes the entry.
LLD_TEST(ac_7_1_an_entry_expires_when_its_ttl_has_passed) {
    ManualClock clock;
    Pages pages = make_cache(2, PolicyKind::lru, clock);
    pages.put("session", "token", 100ms);
    clock.advance(99ms);
    LLD_CHECK(pages.get("session") == std::optional<std::string>("token"));
    clock.advance(1ms);  // exactly 100 ms: expired
    LLD_CHECK(!pages.get("session").has_value());
    LLD_CHECK(pages.stats() == (CacheStats{1, 1, 0, 1}));
    LLD_CHECK_EQ(pages.size(), std::size_t{0});  // the get removed it
    LLD_CHECK(pages.invariants_hold());
}

// No ttl: still there a year later. 24h * 365 is a duration of hours;
// advance takes milliseconds, and the conversion is exact.
LLD_TEST(ac_7_2_without_a_ttl_an_entry_never_expires) {
    ManualClock clock;
    Pages pages = make_cache(2, PolicyKind::lru, clock);
    pages.put("home", "v");
    clock.advance(24h * 365);
    LLD_CHECK(pages.get("home") == std::optional<std::string>("v"));
}

// The first deadline is 100 ms. An overwrite at 60 ms with a ttl of
// 100 ms moves it to 160 ms, so at 120 ms the entry is alive (the old
// deadline would have expired it). An overwrite without a ttl then removes
// the deadline altogether.
LLD_TEST(ac_7_3_an_overwrite_replaces_the_ttl) {
    ManualClock clock;
    Pages pages = make_cache(2, PolicyKind::lru, clock);
    pages.put("session", "t1", 100ms);
    clock.advance(60ms);
    pages.put("session", "t2", 100ms);  // now expires at 160 ms
    clock.advance(60ms);
    LLD_CHECK(pages.get("session") == std::optional<std::string>("t2"));
    pages.put("session", "t3");  // no ttl: no longer expires
    clock.advance(1h);
    LLD_CHECK(pages.get("session") == std::optional<std::string>("t3"));
    LLD_CHECK(pages.invariants_hold());
}

// FR-8. The cache is full with session (expires at 10 ms) and home, and
// the get makes home the LRU victim. At 10 ms, put cart removes the
// expired session first, has room, and evicts nothing: home survives.
LLD_TEST(ac_7_4_expired_entries_go_before_a_live_one_is_evicted) {
    ManualClock clock;
    Pages pages = make_cache(2, PolicyKind::lru, clock);
    pages.put("session", "t", 10ms);
    pages.put("home", "v");
    static_cast<void>(pages.get("session"));  // home is now the LRU victim
    clock.advance(10ms);
    LLD_CHECK(!pages.put("cart", "v").has_value());  // nothing live evicted
    LLD_CHECK(pages.contains("home"));
    LLD_CHECK(pages.stats() == (CacheStats{1, 0, 0, 1}));
}

// At 20 ms, a (deadline 10 ms) and b (deadline 20 ms) have expired.
// contains says no for both, but it cannot remove them (it is const), so
// size still counts 3 until remove_expired takes the two out.
LLD_TEST(ac_7_5_an_expired_entry_is_not_contained_until_removed) {
    ManualClock clock;
    Pages pages = make_cache(3, PolicyKind::lfu, clock);
    pages.put("a", "v", 10ms);
    pages.put("b", "v", 20ms);
    pages.put("c", "v");
    clock.advance(20ms);
    LLD_CHECK(!pages.contains("a"));
    LLD_CHECK(!pages.contains("b"));
    LLD_CHECK_EQ(pages.size(), std::size_t{3});  // still held, not yet removed
    LLD_CHECK_EQ(pages.remove_expired(), std::size_t{2});
    LLD_CHECK_EQ(pages.size(), std::size_t{1});
    LLD_CHECK(pages.stats() == (CacheStats{0, 0, 0, 2}));
    LLD_CHECK(pages.invariants_hold());
}

// A ttl of 0 or less throws before anything changes: home keeps v1 (its
// 5 ms ttl never runs out, because still_clock never moves), and cart is
// not added.
LLD_TEST(ac_7_6_a_ttl_must_be_positive) {
    Pages pages = make_cache(2, PolicyKind::lru);
    pages.put("home", "v1", 5ms);
    LLD_CHECK_THROWS(pages.put("home", "v2", 0ms), std::invalid_argument);
    LLD_CHECK_THROWS(pages.put("cart", "v", -1ms), std::invalid_argument);
    LLD_CHECK(pages.get("home") == std::optional<std::string>("v1"));
    LLD_CHECK(!pages.contains("cart"));
}

// Two puts fail inside the policy (FlakyPolicy, as in step 1). The first,
// a new key with a ttl, must take its new deadline away again; the second,
// an overwrite without a ttl, must keep home's old deadline. Then
// invariants_hold checks that deadlines_ and the entries agree, and at
// 50 ms home has expired on its original deadline.
LLD_TEST(ac_7_7_a_failed_put_leaves_no_deadline_behind) {
    auto owner = std::make_unique<FlakyPolicy>();
    FlakyPolicy& policy = *owner;
    ManualClock clock;
    Pages pages(2, std::move(owner), clock);
    pages.put("home", "v1", 50ms);
    policy.fail_insert = true;
    LLD_CHECK_THROWS(pages.put("cart", "v", 10ms), std::bad_alloc);
    policy.fail_insert = false;
    policy.fail_access = true;
    LLD_CHECK_THROWS(pages.put("home", "v2"), std::bad_alloc);  // would have removed the ttl
    policy.fail_access = false;
    LLD_CHECK(pages.invariants_hold());
    clock.advance(50ms);
    LLD_CHECK(!pages.contains("home"));  // the old ttl still holds
    LLD_CHECK(pages.stats() == (CacheStats{0, 0, 0, 0}));
}
// [/snippet:ttl-tests]

// [snippet:ttl-model-test]
// The step 1 model test, with time: a put may carry a ttl of 1 to 30 ms,
// and one operation in ten moves both clocks forward 1 to 5 ms.
// The operation is chosen from random() % 20: 0-8 get, 9-12 put without a
// ttl, 13-16 put with a ttl, 17 erase, 18-19 move time. After every
// operation, contains is compared too, since it now depends on time.
LLD_TEST(inv_every_policy_matches_the_model_with_expiry) {
    for (const PolicyKind kind : {PolicyKind::lru, PolicyKind::lfu, PolicyKind::fifo}) {
        int breaks = 0;
        // The cache reads this clock; the model keeps its own time in
        // milliseconds, and the two are always moved together.
        ManualClock clock;
        Cache<int, int> cache(5, std::make_unique<CheckedPolicy<int>>(make_policy<int>(kind), breaks), clock);
        Model model(5, kind);
        std::mt19937 random(2027);
        int disagreements = 0;
        for (int step = 0; step < 20'000; ++step) {
            const int key = static_cast<int>(random() % 12);
            const unsigned op = random() % 20;
            if (op < 9) {
                if (cache.get(key) != model.get(key)) ++disagreements;
            } else if (op < 13) {
                if (cache.put(key, step) != model.put(key, step)) ++disagreements;
            } else if (op < 17) {
                const long ttl = 1 + static_cast<long>(random() % 30);
                if (cache.put(key, step, std::chrono::milliseconds(ttl)) != model.put(key, step, ttl)) {
                    ++disagreements;
                }
            } else if (op < 18) {
                if (cache.erase(key) != model.erase(key)) ++disagreements;
            } else {
                const long ms = 1 + static_cast<long>(random() % 5);
                clock.advance(std::chrono::milliseconds(ms));
                model.advance(ms);
            }
            if (cache.contains(key) != model.contains(key)) ++disagreements;
            if (cache.size() != model.size() || !cache.invariants_hold()) ++disagreements;
        }
        LLD_CHECK_EQ(disagreements, 0);
        LLD_CHECK_EQ(breaks, 0);
        LLD_CHECK(cache.stats().evictions > 2000);  // both ways of leaving happened
        LLD_CHECK(cache.stats().expirations > 300);
    }
}
// [/snippet:ttl-model-test]

// [snippet:thread-tests]
// Eight threads, one cache, 5,000 random calls each. The schedule is not
// repeatable, so the checks are the ones that hold for every schedule.
// Each get and each get_or_load does exactly one lookup in the cache, a
// hit or a miss, so hits + misses must equal the number of those calls.
// A lost update to the counts, or a broken list, would show.
LLD_TEST(ac_8_1_many_threads_share_one_cache) {
    for (const PolicyKind kind : {PolicyKind::lru, PolicyKind::lfu, PolicyKind::fifo}) {
        SynchronizedCache<int, int> cache(8, make_policy<int>(kind), still_clock);
        // std::atomic: many threads add to it at once, and ++ on an atomic
        // is one indivisible step, so no addition is lost.
        std::atomic<std::size_t> lookups{0};
        {
            std::vector<std::jthread> threads;
            for (unsigned seed = 0; seed < 8; ++seed) {
                // The thread uses the cache and the counter by reference
                // (both outlive it), and gets its own copy of seed, so
                // each thread makes a different random sequence.
                threads.emplace_back([&cache, &lookups, seed] {
                    std::mt19937 random(seed);
                    for (int i = 0; i < 5'000; ++i) {
                        const int key = static_cast<int>(random() % 20);
                        switch (random() % 4) {
                            case 0:
                                static_cast<void>(cache.get(key));
                                ++lookups;
                                break;
                            case 1: cache.put(key, i); break;
                            case 2:
                                static_cast<void>(cache.get_or_load(key, [](int k) { return k * 10; }));
                                ++lookups;
                                break;
                            default: cache.erase(key); break;
                        }
                    }
                });
            }
        }  // the jthreads join here
        const CacheStats stats = cache.stats();
        LLD_CHECK_EQ(stats.hits + stats.misses, lookups.load());
        LLD_CHECK(cache.size() <= 8);
        LLD_CHECK(cache.invariants_hold());
    }
}

// Gate (defined above, not shown): enter_and_wait() records one arrival
// and blocks until open() is called; wait_until_entered(n) blocks until n
// threads have arrived. It uses a mutex and a condition variable, so no
// test needs to sleep and hope.
//
// One thread's load is held inside the gate. While it is held, the main
// thread does a put and a get of another key. If get_or_load kept the
// lock during the load, that put would wait for ever and the test would
// hang; it finishes, so the load does not hold the lock.
LLD_TEST(ac_8_2_a_slow_load_does_not_hold_up_other_keys) {
    SynchronizedCache<std::string, std::string> cache(4, make_policy<std::string>(PolicyKind::lru),
                                                      still_clock);
    Gate gate;
    std::jthread loader([&] {
        static_cast<void>(cache.get_or_load("report", [&](const std::string&) {
            gate.enter_and_wait();
            return std::string("slow");
        }));
    });
    gate.wait_until_entered(1);  // the load is running now
    cache.put("home", "v");      // would wait for ever if the load held the lock
    LLD_CHECK(cache.get("home") == std::optional<std::string>("v"));
    gate.open();
    loader.join();  // wait for the load to finish and store its value
    LLD_CHECK(cache.get("report") == std::optional<std::string>("slow"));
}

// The price of loading outside the lock, checked. Both threads miss home
// and enter the load; the gate holds both until both are in, so neither
// has stored a value when the other looked. Two loads, two misses, and
// one entry in the end (the second put overwrote the first).
LLD_TEST(ac_8_3_two_misses_for_one_key_both_load) {
    SynchronizedCache<std::string, std::string> cache(4, make_policy<std::string>(PolicyKind::lru),
                                                      still_clock);
    Gate gate;
    std::atomic<int> loads{0};
    const auto load = [&](const std::string&) {
        ++loads;
        gate.enter_and_wait();
        return std::string("v");
    };
    {
        std::jthread first([&] { static_cast<void>(cache.get_or_load("home", load)); });
        std::jthread second([&] { static_cast<void>(cache.get_or_load("home", load)); });
        gate.wait_until_entered(2);  // both missed and both are loading
        gate.open();
    }  // first and second join here
    LLD_CHECK_EQ(loads.load(), 2);
    LLD_CHECK_EQ(cache.stats().misses, std::size_t{2});
    LLD_CHECK(cache.get("home") == std::optional<std::string>("v"));
    LLD_CHECK_EQ(cache.size(), std::size_t{1});
}

// A load that throws: the exception reaches the caller and nothing is
// stored. The next call misses again and loads.
LLD_TEST(ac_8_4_a_failed_load_caches_nothing) {
    SynchronizedCache<std::string, std::string> cache(4, make_policy<std::string>(PolicyKind::lru),
                                                      still_clock);
    // `-> std::string` states the return type. The body only throws, so
    // without it the lambda would return void, and get_or_load's
    // constraint (the result must convert to `V`) would reject it.
    const auto fail = [](const std::string&) -> std::string { throw std::runtime_error("no such page"); };
    LLD_CHECK_THROWS(cache.get_or_load("home", fail), std::runtime_error);
    LLD_CHECK_EQ(cache.size(), std::size_t{0});
    LLD_CHECK(cache.get_or_load("home", [](const std::string&) { return std::string("v"); }) == "v");
    LLD_CHECK(cache.stats() == (CacheStats{0, 2, 0, 0}));  // each call missed once
}

// The ttl given to get_or_load reaches the put: 10 ms later the loaded
// value has expired. Misses: the first get_or_load, and the expired get.
LLD_TEST(ac_8_5_a_loaded_value_keeps_its_ttl) {
    ManualClock clock;  // one thread here, so a clock that is moved by hand is safe
    SynchronizedCache<std::string, std::string> cache(4, make_policy<std::string>(PolicyKind::lru),
                                                      clock);
    const auto load = [](const std::string&) { return std::string("token"); };
    LLD_CHECK(cache.get_or_load("session", load, 10ms) == "token");
    clock.advance(10ms);
    LLD_CHECK(!cache.get("session").has_value());
    LLD_CHECK(cache.stats() == (CacheStats{0, 2, 0, 1}));
}
// [/snippet:thread-tests]
