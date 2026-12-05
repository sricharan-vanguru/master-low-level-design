#pragma once

#include <cassert>
#include <cstddef>
#include <iterator>
#include <list>
#include <unordered_map>

#include "eviction_policy.hpp"

namespace evict {

// [snippet:lfu]
// Least frequently used: evicts the key with the fewest uses (its insert
// counts as one, and each access adds one). Among keys with the same
// count, the least recently used goes. Every operation is O(1) on
// average.
//
// Keys with the same count share a bucket, and the buckets are kept in
// increasing order of count, so the victim is at the back of the first
// bucket. An access moves a key to the bucket for count + 1, which is
// the next bucket or a new one inserted right after: no search, and no
// sorting. No bucket is ever empty; an emptied bucket is erased.
template <typename K>
class LfuPolicy final : public EvictionPolicy<K> {
public:
    // A new key has one use, so it belongs in the bucket for count 1, at
    // the front (most recent). Each step that can throw comes before any
    // change that could not be undone.
    void on_insert(const K& key) override {
        assert(!where_.contains(key));
        // A list of one element, holding a copy of key. Making it may
        // throw (it allocates), but then nothing has changed yet.
        std::list<K> node{key};  // the key's node, made before anything changes
        // Counts start at 1 and the buckets are in increasing order, so a
        // bucket for count 1, if there is one, is the first. Make one only
        // if it is missing.
        const bool made_bucket = buckets_.empty() || buckets_.front().uses != 1;
        // Bucket{1, {}}: uses is 1 and keys is an empty list. May throw.
        if (made_bucket) buckets_.push_front(Bucket{1, {}});
        try {
            // Record where the key will live: the first bucket, and its node.
            where_.emplace(key, Place{buckets_.begin(), node.begin()});
        } catch (...) {
            // Undo only what this call did; an existing bucket stays.
            if (made_bucket) buckets_.pop_front();
            throw;
        }
        // splice does not throw, and node.begin() now points into the bucket
        // (splice moves the node itself, so iterators to it stay valid and
        // the local list `node` is left empty).
        buckets_.front().keys.splice(buckets_.front().keys.begin(), node);
    }

    // One more use: move the key from its bucket (count n) to the front of
    // the bucket for count n + 1, making that bucket if it does not exist.
    void on_access(const K& key) override {
        const auto found = where_.find(key);
        assert(found != where_.end());
        // A reference, so the update to place.bucket below changes the
        // Place stored in the map, not a copy of it.
        Place& place = found->second;
        const BucketIt from = place.bucket;  // the bucket the key is in now
        // std::next(from) is the bucket after it, or buckets_.end() if
        // from is the last. The counts strictly increase along the list,
        // so if a bucket for count + 1 exists, it is that one.
        BucketIt to = std::next(from);
        if (to == buckets_.end() || to->uses != from->uses + 1) {
            // insert(position, value) puts the new bucket before `to`, which
            // is right after `from`, and returns an iterator to it.
            to = buckets_.insert(to, Bucket{from->uses + 1, {}});  // may throw: nothing has changed
        }
        // Move the key's own node from `from` to the front of `to`: no copy,
        // no allocation, and place.key still points at it.
        to->keys.splice(to->keys.begin(), from->keys, place.key);
        place.bucket = to;
        // Keep "no bucket is ever empty": if that was the last key in
        // `from`, the bucket goes. Other iterators are not affected.
        if (from->keys.empty()) buckets_.erase(from);
    }

    // Removes the key's node, then its bucket if that is now empty, then
    // its map entry, which holds the iterators, last.
    void on_erase(const K& key) noexcept override {
        const auto found = where_.find(key);
        assert(found != where_.end());
        const BucketIt bucket = found->second.bucket;
        bucket->keys.erase(found->second.key);
        if (bucket->keys.empty()) buckets_.erase(bucket);
        where_.erase(found);
    }

    // The first bucket has the lowest count; its back is the key among
    // those that was used longest ago.
    [[nodiscard]] const K& victim() const noexcept override {
        assert(!buckets_.empty());
        return buckets_.front().keys.back();
    }

    [[nodiscard]] std::size_t size() const noexcept override { return where_.size(); }

private:
    struct Bucket {
        std::size_t uses;    // how many times each key here was used
        std::list<K> keys;   // most recently used first; never empty
    };
    // A short name for "a position in the list of buckets".
    using BucketIt = typename std::list<Bucket>::iterator;
    // Where one key lives: which bucket, and which node inside that
    // bucket's list. Two iterators, so no search is ever needed.
    struct Place {
        BucketIt bucket;
        typename std::list<K>::iterator key;
    };

    // A list of buckets, not a vector: inserting or erasing a bucket never
    // moves the others, so the BucketIt values stored in where_ stay valid.
    std::list<Bucket> buckets_;  // uses strictly increasing from the front
    std::unordered_map<K, Place> where_;
};
// [/snippet:lfu]

}  // namespace evict
