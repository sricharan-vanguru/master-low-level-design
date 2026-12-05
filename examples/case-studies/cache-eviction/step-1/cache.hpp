#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <utility>

#include "eviction_policy.hpp"

namespace evict {

struct CacheStats {
    std::size_t hits = 0;
    std::size_t misses = 0;
    std::size_t evictions = 0;

    friend bool operator==(const CacheStats&, const CacheStats&) = default;
};

// [snippet:cache]
// A cache that holds at most capacity entries and, when it is full, asks
// its policy which one to evict. It owns its values and its policy.
//
// K: as EvictionPolicy requires, and its move constructor must not
// throw (put returns the evicted key). V must be copyable, and its move
// constructor and move assignment must not throw. get returns a copy:
// the next put may evict the entry, and a reference to it would dangle.
//
// Every member gives the strong guarantee: if it throws, the cache and
// its stats are as they were.
//
// Thread safety: not safe; see SynchronizedCache in step 2.
template <typename K, typename V>
class Cache {
public:
    // Throws std::invalid_argument if capacity is 0 or policy is null.
    // The policy arrives as a std::unique_ptr, the one owner of a heap
    // object. The caller hands it over (a temporary, or std::move), and the
    // initialiser policy_(std::move(policy)) moves it on into the member,
    // so from here the cache alone owns the policy and deletes it when the
    // cache is destroyed. The checks run after the members are set. If
    // one throws, the members already built are destroyed, so the policy
    // is still deleted: nothing leaks.
    Cache(std::size_t capacity, std::unique_ptr<EvictionPolicy<K>> policy)
        : capacity_(capacity), policy_(std::move(policy)) {
        if (capacity_ == 0) throw std::invalid_argument("capacity must be at least 1");
        if (!policy_) throw std::invalid_argument("a cache needs an eviction policy");
    }

    // A hit counts as a use, so it can change what is evicted next.
    // Returns a copy of the value, or std::nullopt ("nothing") on a miss.
    [[nodiscard]] std::optional<V> get(const K& key) {
        // find returns an iterator: a position in the map. If the key is
        // absent, it is the special position entries_.end().
        const auto found = entries_.find(key);
        if (found == entries_.end()) {
            ++stats_.misses;
            return std::nullopt;
        }
        // found->first is the key and found->second the value. Copy the
        // value first: if the copy throws, no use has been recorded yet.
        std::optional<V> copy{found->second};  // may throw: nothing has changed
        // Then tell the policy. If this throws, the copy is thrown away and
        // the hit is not counted, so the cache is still as it was.
        policy_->on_access(key);
        ++stats_.hits;
        return copy;
    }

    // Adds or overwrites. Returns the key evicted to make room, if any.
    std::optional<K> put(const K& key, V value);

    // Returns whether the key was there. Not an eviction, so the
    // evictions count does not change.
    bool erase(const K& key) noexcept {
        const auto found = entries_.find(key);
        if (found == entries_.end()) return false;
        // Tell the policy, then remove the entry through the iterator
        // found above, with no second search. Neither step throws.
        policy_->on_erase(key);
        entries_.erase(found);
        return true;
    }

    // Looks without using: the policy is not told, so a contains never
    // changes which key is evicted next.
    [[nodiscard]] bool contains(const K& key) const { return entries_.contains(key); }
    [[nodiscard]] std::size_t size() const noexcept { return entries_.size(); }
    [[nodiscard]] std::size_t capacity() const noexcept { return capacity_; }
    [[nodiscard]] CacheStats stats() const noexcept { return stats_; }

    // INV-1 and INV-2: never more entries than capacity, and the policy
    // tracks exactly as many keys as the cache holds.
    [[nodiscard]] bool invariants_hold() const noexcept {
        return entries_.size() <= capacity_ && policy_->size() == entries_.size();
    }

private:
    std::size_t capacity_;
    // The policy lives on the heap behind a pointer to the base class, so
    // any of LruPolicy, LfuPolicy, or FifoPolicy can sit here. The
    // `->` calls go to whichever one it is (a virtual call).
    std::unique_ptr<EvictionPolicy<K>> policy_;
    // The entries themselves: key to value, found by hashing the key.
    std::unordered_map<K, V> entries_;
    CacheStats stats_;  // every count starts at 0
};
// [/snippet:cache]

// [snippet:put]
// Adds a key, or overwrites the value of a key that is already there.
// value is taken by value (a copy or a move made by the caller), so put
// can move it into the map without copying it again. Returns the evicted
// key, or std::nullopt if nothing had to go. Overwriting never evicts.
template <typename K, typename V>
std::optional<K> Cache<K, V>::put(const K& key, V value) {
    // `if (init; condition)`: found exists only inside this if. The key is
    // already in the cache, so this is an overwrite, which counts as a use.
    if (const auto found = entries_.find(key); found != entries_.end()) {
        policy_->on_access(key);             // may throw: nothing has changed
        // std::move hands value's contents over instead of copying them.
        found->second = std::move(value);    // does not throw
        return std::nullopt;
    }
    // Choose the victim before the new key exists, so the new key cannot
    // be chosen. Copy it: the reference is only good until the policy
    // changes, and on_insert changes it.
    // victim starts empty. Only a full cache needs one: emplace copies
    // the key the policy names into the optional.
    std::optional<K> victim;
    if (entries_.size() == capacity_) victim.emplace(policy_->victim());

    // try_emplace adds key -> value (the key is known to be absent) and
    // returns a pair; .first is an iterator to the new entry, kept so the
    // undo below can remove it. For a moment the map may hold
    // capacity + 1 entries.
    const auto added = entries_.try_emplace(key, std::move(value)).first;  // may throw
    try {
        policy_->on_insert(key);
    } catch (...) {
        // catch (...) catches any exception. Undo the add, then `throw;`
        // sends the same exception on to the caller.
        entries_.erase(added);  // undo: the cache is as it was
        throw;
    }
    // Nothing below throws, so the eviction cannot be left half done.
    // `if (victim)` is true when the optional holds a key; *victim reads
    // it. The victim is an old key, never the one just added.
    if (victim) {
        policy_->on_erase(*victim);
        entries_.erase(*victim);
        ++stats_.evictions;
    }
    return victim;  // the evicted key, or std::nullopt
}
// [/snippet:put]

}  // namespace evict
