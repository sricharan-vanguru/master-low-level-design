#pragma once

#include "clock.hpp"

#include <chrono>
#include <cstddef>
#include <iterator>
#include <list>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace cache {

struct CacheStats {
    std::size_t hits = 0;
    std::size_t misses = 0;     // absent or expired
    std::size_t expired = 0;    // the misses that found an entry too old
    std::size_t evictions = 0;  // entries removed to make room; some may
                                // already have expired

    friend bool operator==(const CacheStats&, const CacheStats&) = default;
};

// [snippet:ttl-cache]
// A bounded cache whose entries expire a fixed time after they were
// written. Every entry has the same time to live, so the oldest write is
// also the first to expire: one list in write order serves both expiry
// and eviction.
//
// K must be copyable and hashable, with a hash and an equality that do
// not throw. V must be copyable, and its move assignment must not throw.
// get returns a copy, never a reference: the entry can expire or be
// evicted by the next call, and a reference to it would dangle.
//
// Thread safety: not safe. Lifetime: the clock must outlive the cache.
//
// `template <typename K, typename V>`: `K` is the key type and `V` the value
// type. The class is written once, and the compiler makes a separate
// version for each pair it is used with, such as
// TtlCache<std::string, Product> in the caching proxy below.
template <typename K, typename V>
class TtlCache {
public:
    // Throws std::invalid_argument for a capacity of 0 or a time to live
    // that is not positive.
    // capacity: the most entries kept at once. ttl: how long each entry
    // may be served after it is written. clock: where "now" comes from.
    // The cache keeps the clock's address (&clock), not a copy of it.
    // If the check throws, no cache is created, so a bad configuration
    // can never be used.
    TtlCache(std::size_t capacity, std::chrono::milliseconds ttl, const Clock& clock)
        : clock_(&clock), ttl_(ttl), capacity_(capacity) {
        if (capacity_ == 0 || ttl_.count() <= 0) {
            throw std::invalid_argument("a cache needs room and a positive time to live");
        }
    }

    // Each entry holds an iterator into this cache's own list, so a
    // member-wise copy would point into the other cache's list.
    // `= delete` makes any attempt to copy a cache a compile error.
    TtlCache(const TtlCache&) = delete;
    TtlCache& operator=(const TtlCache&) = delete;


    // The value, if present and younger than the time to live. An
    // expired entry is removed and counted as a miss.
    [[nodiscard]] std::optional<V> get(const K& key);

    // Stores a copy of value, replacing any old one and restarting its
    // time to live. When that makes the cache too full, removes the
    // oldest write. Strong guarantee: if a copy throws, nothing changed.
    void put(const K& key, const V& value);

    // Removes the entry, if there is one; true if something was removed.
    bool invalidate(const K& key);

    // Includes expired entries that no call has removed yet.
    [[nodiscard]] std::size_t size() const noexcept { return entries_.size(); }
    [[nodiscard]] CacheStats stats() const noexcept { return stats_; }

private:
    // The write order: a linked list of keys, oldest write at the front.
    using Order = std::list<K>;
    // What the map stores for each key.
    struct Entry {
        V value;                    // the cache's own copy of the value
        Clock::time_point expires;  // the moment it stops being served
        // An iterator is a position in a container, here a pointer-like
        // handle to one node of the list, so the key can be moved or
        // removed in O(1) without searching the list. `typename` tells the
        // compiler that Order::iterator, which depends on `K`, is a type.
        typename Order::iterator place;  // this key's node in by_age_
    };
    // Key to entry, found in O(1) on average by hashing the key.
    using Entries = std::unordered_map<K, Entry>;

    // Erases one entry from both containers; `found` must point at a real
    // entry. noexcept: erasing never throws (the hash and equality of `K`
    // must not throw), which put and get rely on.
    void remove(typename Entries::iterator found) noexcept;

    const Clock* clock_;  // not owned: the cache only reads the time from it
    std::chrono::milliseconds ttl_;
    std::size_t capacity_;
    Entries entries_;
    Order by_age_;  // keys, oldest write first
    CacheStats stats_;
};
// [/snippet:ttl-cache]

// [snippet:get]
// Looks a key up. Three outcomes: no entry (a miss), an entry that is too
// old (removed, and a miss), or a fresh entry (a copy of its value, and a
// hit). Strong guarantee: if copying the value throws, the cache and its
// counts are as they were.
template <typename K, typename V>
std::optional<V> TtlCache<K, V>::get(const K& key) {
    // find returns an iterator to the key's map element, or end() if the
    // key is not there. found->first is the key, found->second the Entry.
    const auto found = entries_.find(key);
    if (found == entries_.end()) {
        ++stats_.misses;
        return std::nullopt;
    }
    // `>=`: an entry written at 0 s with a 30 s time to live expires at
    // exactly 30 s, and is still served at 29.999 s.
    if (clock_->now() >= found->second.expires) {
        // After this, `found` points at an erased element; it is not used
        // again.
        remove(found);  // too old to serve, and no use to keep
        ++stats_.misses;
        ++stats_.expired;
        return std::nullopt;
    }
    // Copy the value out first; if that copy throws, the hit below is
    // never counted and nothing in the cache has changed.
    std::optional<V> copy = found->second.value;
    ++stats_.hits;
    return copy;  // the caller gets its own copy, which cannot dangle
}
// [/snippet:get]

// [snippet:put]
// Stores a copy of `value` under `key`, fresh for one time to live from
// now. Two paths: an existing key is updated in place and becomes the
// newest write; a new key is added to the list and the map, and then, if
// the cache is over capacity, the oldest write is evicted. Strong
// guarantee: every step that can throw runs before anything is changed,
// or is undone if it fails, and every step after it cannot throw.
template <typename K, typename V>
void TtlCache<K, V>::put(const K& key, const V& value) {
    // The new deadline: now plus the time to live, for example 0 s + 30 s.
    const Clock::time_point expires = clock_->now() + ttl_;
    // An if with an initializer: `found` exists only inside this if.
    if (const auto found = entries_.find(key); found != entries_.end()) {
        // An existing key. Make the risky copy into a local first; then
        // std::move hands its contents over instead of copying again.
        V copy = value;                         // may throw; nothing changed yet
        found->second.value = std::move(copy);  // cannot throw, by the rule above
        found->second.expires = expires;
        // splice relinks the key's existing node at the end of the same
        // list: no copy, no allocation, no exception. The node itself does
        // not move in memory, so the iterator in `place` stays valid.
        by_age_.splice(by_age_.end(), by_age_, found->second.place);  // now the newest
        // The number of entries did not change, so there is nothing to
        // evict.
        return;
    }
    // A new key. First, put a copy of it at the back of the list. If this
    // throws, push_back itself leaves the list as it was.
    by_age_.push_back(key);  // may throw; nothing changed yet
    try {
        // std::prev(by_age_.end()) is the position of the last node: the
        // one just pushed. Entry{...} copies the value (it may throw), and
        // try_emplace adds a map element holding a copy of the key and
        // that Entry (it may throw too, for example if memory runs out).
        entries_.try_emplace(key, Entry{value, expires, std::prev(by_age_.end())});
    } catch (...) {
        // catch (...) catches any exception. Take the key back off the
        // list, so the list and the map hold the same keys again; then
        // `throw;` sends the same exception on to the caller.
        by_age_.pop_back();  // undo, so a failed put changes nothing
        throw;
    }
    // At most one entry too many. The front of the list is the oldest
    // write, and with a capacity of at least 1 it is never the key just
    // added. find and remove do not throw (`K`'s hash and equality must
    // not throw), so the guarantee still holds.
    if (entries_.size() > capacity_) {
        remove(entries_.find(by_age_.front()));  // the oldest write
        ++stats_.evictions;
    }
}
// [/snippet:put]

template <typename K, typename V>
bool TtlCache<K, V>::invalidate(const K& key) {
    const auto found = entries_.find(key);
    if (found == entries_.end()) {
        return false;
    }
    remove(found);
    return true;
}

template <typename K, typename V>
void TtlCache<K, V>::remove(typename Entries::iterator found) noexcept {
    by_age_.erase(found->second.place);
    entries_.erase(found);
}

}  // namespace cache
