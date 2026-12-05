#pragma once

#include <concepts>
#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <type_traits>
#include <utility>

#include "cache.hpp"
#include "clock.hpp"
#include "eviction_policy.hpp"

namespace evict {

// [snippet:synchronized]
// A Cache that many threads can share. Every call takes one mutex for
// the whole of the Cache call, so each call sees and leaves the cache
// whole, and the stats add up.
//
// A plain mutex, not a reader-writer lock: get is not a read. A hit
// tells the policy, and the policy moves the key (LRU) or changes its
// count (LFU), so two gets at once would race on the policy's lists.
//
// Lifetime: the clock must outlive the cache, and its now() must be safe
// to call from several threads at once (SteadyClock's is).
//
// The wrapper owns the Cache by value and offers the same members. Each
// one but get_or_load (below) is two lines: lock, then call the cache.
template <typename K, typename V>
class SynchronizedCache {
public:
    using Ttl = typename Cache<K, V>::Ttl;

    // Builds the Cache inside the wrapper, passing on its arguments; the
    // policy is moved along, so the Cache ends up owning it. Throws what
    // the Cache constructor throws.
    SynchronizedCache(std::size_t capacity, std::unique_ptr<EvictionPolicy<K>> policy,
                      const Clock& clock)
        : cache_(capacity, std::move(policy), clock) {}

    // std::lock_guard is an RAII lock: making it locks mutex_ (waiting if
    // another thread holds it), and it unlocks when `lock` is destroyed at
    // the closing brace, even if cache_.get throws. The return value is
    // built before that, so the whole Cache call runs under the lock.
    [[nodiscard]] std::optional<V> get(const K& key) {
        const std::lock_guard lock(mutex_);
        return cache_.get(key);
    }

    std::optional<K> put(const K& key, V value, std::optional<Ttl> ttl = std::nullopt) {
        const std::lock_guard lock(mutex_);
        return cache_.put(key, std::move(value), ttl);
    }

    bool erase(const K& key) {
        const std::lock_guard lock(mutex_);
        return cache_.erase(key);
    }

    // Even these short reads take the lock: another thread may be in the
    // middle of a put, and reading the map then would be a data race.
    [[nodiscard]] std::size_t size() const {
        const std::lock_guard lock(mutex_);
        return cache_.size();
    }
    [[nodiscard]] CacheStats stats() const {
        const std::lock_guard lock(mutex_);
        return cache_.stats();
    }
    [[nodiscard]] bool invariants_hold() const {
        const std::lock_guard lock(mutex_);
        return cache_.invariants_hold();
    }

    // Returns the cached value, or loads it with load(key), caches it, and
    // returns it. If load throws, nothing is cached and the exception
    // reaches the caller.
    //
    // load runs without the lock, so a slow load does not hold up other
    // keys. The price: two threads that miss the same key at the same time
    // both load it, and the second put overwrites the first.
    //
    // Load is any callable (a lambda, a function, ...). The requires line
    // is a constraint: calling load with a key must give something that
    // converts to V, or the call does not compile.
    template <typename Load>
        requires std::convertible_to<std::invoke_result_t<Load&, const K&>, V>
    V get_or_load(const K& key, Load load, std::optional<Ttl> ttl = std::nullopt) {
        // Lock 1, in its own { } block, so it ends at the block's closing
        // brace. A hit returns from inside it (std::move takes the value
        // out of the optional instead of copying it), and the lock is
        // released on the way out.
        {
            const std::lock_guard lock(mutex_);
            if (std::optional<V> hit = cache_.get(key)) return std::move(*hit);
        }
        // No lock held: other threads use the cache while load runs. If
        // load throws, nothing has been cached.
        V value = std::invoke(load, key);
        // Lock 2, held to the end of the function. Another thread may have
        // stored this key meanwhile; then this put is an overwrite. put
        // takes a copy of value, so value can still be returned.
        const std::lock_guard lock(mutex_);
        cache_.put(key, value, ttl);
        return value;
    }

private:
    // mutable: the const members (size, stats, invariants_hold) must lock
    // too, and locking changes the mutex.
    mutable std::mutex mutex_;
    Cache<K, V> cache_;
};
// [/snippet:synchronized]

}  // namespace evict
