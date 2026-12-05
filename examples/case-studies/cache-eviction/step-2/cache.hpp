#pragma once

#include <chrono>
#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <utility>

#include "clock.hpp"
#include "eviction_policy.hpp"

namespace evict {

struct CacheStats {
    std::size_t hits = 0;
    std::size_t misses = 0;       // absent or expired
    std::size_t evictions = 0;    // live entries removed to make room
    std::size_t expirations = 0;  // entries removed because their time ran out

    friend bool operator==(const CacheStats&, const CacheStats&) = default;
};

// [snippet:cache]
// A cache that holds at most capacity entries and, when it is full, asks
// its policy which one to evict. An entry may also have a time to live;
// once that has passed, the entry is never returned, and it is removed
// before any live entry is evicted. It owns its values and its policy.
//
// K: as EvictionPolicy requires, and its move constructor must not
// throw (put returns the evicted key). V must be copyable, and its move
// constructor and move assignment must not throw. get returns a copy:
// the next put may evict the entry, and a reference to it would dangle.
//
// Every member gives the strong guarantee for the live entries: if it
// throws, they are as they were. One exception: put may already have
// removed expired entries and counted them in stats().expirations.
//
// Lifetime: the clock must outlive the cache. Thread safety: not safe;
// SynchronizedCache adds a lock.
template <typename K, typename V>
class Cache {
public:
    using Ttl = std::chrono::milliseconds;

    // Throws std::invalid_argument if capacity is 0 or policy is null.
    Cache(std::size_t capacity, std::unique_ptr<EvictionPolicy<K>> policy, const Clock& clock)
        : capacity_(capacity), policy_(std::move(policy)), clock_(clock) {
        if (capacity_ == 0) throw std::invalid_argument("capacity must be at least 1");
        if (!policy_) throw std::invalid_argument("a cache needs an eviction policy");
    }

    // Not copyable or movable: each entry holds an iterator into
    // deadlines_, and moving a map may invalidate its end() iterator.
    Cache(const Cache&) = delete;
    Cache& operator=(const Cache&) = delete;


    // A hit counts as a use. An expired entry is a miss, and is removed.
    [[nodiscard]] std::optional<V> get(const K& key) {
        const auto found = entries_.find(key);
        if (found == entries_.end()) {
            ++stats_.misses;
            return std::nullopt;
        }
        if (expired(found->second, clock_.now())) {
            remove(found);
            ++stats_.misses;
            ++stats_.expirations;
            return std::nullopt;
        }
        std::optional<V> copy{found->second.value};  // may throw: nothing has changed
        policy_->on_access(key);
        ++stats_.hits;
        return copy;
    }

    // Adds or overwrites. With a ttl the entry expires that long from now;
    // without one it does not expire. An overwrite replaces the old ttl.
    // Returns the key evicted to make room, if any. Throws
    // std::invalid_argument for a ttl that is not positive.
    std::optional<K> put(const K& key, V value, std::optional<Ttl> ttl = std::nullopt);

    // Returns whether the key was there, expired or not. Not an eviction.
    bool erase(const K& key) noexcept {
        const auto found = entries_.find(key);
        if (found == entries_.end()) return false;
        remove(found);
        return true;
    }

    // Removes every expired entry, and returns how many there were.
    std::size_t remove_expired() { return remove_expired(clock_.now()); }

    // Looks without using: the policy is not told. False once expired.
    [[nodiscard]] bool contains(const K& key) const {
        const auto found = entries_.find(key);
        return found != entries_.end() && !expired(found->second, clock_.now());
    }

    // Entries held, including expired ones that have not been removed yet.
    [[nodiscard]] std::size_t size() const noexcept { return entries_.size(); }
    [[nodiscard]] std::size_t capacity() const noexcept { return capacity_; }
    [[nodiscard]] CacheStats stats() const noexcept { return stats_; }

    // INV-1, INV-2, INV-5: never more entries than capacity; the policy
    // tracks exactly as many keys as the cache holds; every deadline
    // belongs to the entry it names, and each entry has at most one.
    // O(n): for tests.
    [[nodiscard]] bool invariants_hold() const {
        if (entries_.size() > capacity_ || policy_->size() != entries_.size()) return false;
        std::size_t with_deadline = 0;
        for (const auto& [key, entry] : entries_) {
            if (entry.deadline == deadlines_.end()) continue;
            if (entry.deadline->second != key) return false;
            ++with_deadline;
        }
        return with_deadline == deadlines_.size();
    }

private:
    using TimePoint = Clock::time_point;
    // Deadlines in time order, so the expired ones are always at the front.
    using Deadlines = std::multimap<TimePoint, K>;
    struct Entry {
        V value;
        typename Deadlines::iterator deadline;  // deadlines_.end(): never expires
    };
    using Entries = std::unordered_map<K, Entry>;

    [[nodiscard]] bool expired(const Entry& entry, TimePoint now) const noexcept {
        return entry.deadline != deadlines_.end() && entry.deadline->first <= now;
    }

    // Forgets an entry everywhere. Does not throw.
    void remove(typename Entries::iterator found) noexcept {
        policy_->on_erase(found->first);
        if (found->second.deadline != deadlines_.end()) deadlines_.erase(found->second.deadline);
        entries_.erase(found);
    }

    std::size_t remove_expired(TimePoint now) noexcept {
        std::size_t removed = 0;
        while (!deadlines_.empty() && deadlines_.begin()->first <= now) {
            remove(entries_.find(deadlines_.begin()->second));
            ++removed;
        }
        stats_.expirations += removed;
        return removed;
    }

    std::size_t capacity_;
    std::unique_ptr<EvictionPolicy<K>> policy_;
    const Clock& clock_;
    Deadlines deadlines_;

    Entries entries_;
    CacheStats stats_;
};
// [/snippet:cache]

// [snippet:put]
// Step 1's put, plus a deadline. ttl is an optional time to live: no ttl
// means the entry never expires. Returns the evicted key, if any. Throws
// std::invalid_argument for a ttl of zero or less, before changing
// anything. If a later step throws, the live entries are as they were and
// no new deadline is left behind (only already expired entries may have
// gone).
template <typename K, typename V>
std::optional<K> Cache<K, V>::put(const K& key, V value, std::optional<Ttl> ttl) {
    // `ttl &&` first: *ttl is read only when the optional holds a value.
    if (ttl && *ttl <= Ttl::zero()) throw std::invalid_argument("a time to live must be positive");
    // Read the clock once, so every step below agrees on what "now" is.
    const TimePoint now = clock_.now();
    // Removes, from the front of deadlines_, every entry whose deadline is
    // at or before now, and counts each as an expiration. It does not
    // throw. After it, every entry left is live, including `key` if it is
    // there, so an overwrite below never revives an expired entry.
    remove_expired(now);  // an expired entry goes before any live one is evicted

    // The new deadline is made first, and dropped again if a later step
    // throws, so a failed put leaves no deadline behind.
    // With a ttl: add (now + ttl, key) to the multimap and keep the
    // iterator to it. Without one: deadlines_.end(), which means "never".
    // `?:` picks one; both sides have the same iterator type.
    const auto deadline = ttl ? deadlines_.emplace(now + *ttl, key) : deadlines_.end();  // may throw
    // The undo for that step, as a small function. [&] lets it use
    // `deadline` and this cache by reference. It does nothing when there
    // is no new deadline; noexcept, because erasing through an iterator
    // cannot fail.
    const auto drop_deadline = [&]() noexcept {
        if (deadline != deadlines_.end()) deadlines_.erase(deadline);
    };

    // The key is there (and live): an overwrite, which is a use.
    if (const auto found = entries_.find(key); found != entries_.end()) {
        try {
            policy_->on_access(key);
        } catch (...) {
            drop_deadline();  // the old value and old deadline are untouched
            throw;
        }
        // Nothing below throws. Replace the value, drop the old deadline
        // (if it had one), and point the entry at the new one, which may
        // be end(): an overwrite without a ttl stops the entry expiring.
        Entry& entry = found->second;
        entry.value = std::move(value);
        if (entry.deadline != deadlines_.end()) deadlines_.erase(entry.deadline);
        entry.deadline = deadline;
        return std::nullopt;
    }

    // A new key. As in step 1, choose the victim first, so the new key
    // cannot be chosen; because expired entries are already gone, the
    // cache is full only if all its entries are live. added is declared
    // here so that the second try below can use it.
    std::optional<K> victim;
    typename Entries::iterator added;
    try {
        // Copying the victim's key and adding the entry may each throw;
        // either way, the only change so far is the new deadline.
        if (entries_.size() == capacity_) victim.emplace(policy_->victim());
        added = entries_.try_emplace(key, Entry{std::move(value), deadline}).first;
    } catch (...) {
        drop_deadline();
        throw;
    }
    try {
        policy_->on_insert(key);
    } catch (...) {
        // Undo both changes, newest first: the entry, then its deadline.
        entries_.erase(added);
        drop_deadline();
        throw;
    }
    // Nothing below throws. remove forgets the victim everywhere: in the
    // policy, in deadlines_ (if it had one), and in entries_.
    if (victim) {
        remove(entries_.find(*victim));
        ++stats_.evictions;
    }
    return victim;
}
// [/snippet:put]

}  // namespace evict
