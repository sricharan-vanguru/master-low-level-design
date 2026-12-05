#pragma once

#include <cassert>
#include <cstddef>
#include <list>
#include <unordered_map>

#include "eviction_policy.hpp"

namespace evict {

// [snippet:fifo]
// First in, first out: evicts the key that was inserted longest ago,
// however often it is used. The same list and map as LruPolicy, but an
// access changes nothing. where_ is still needed, so that on_erase can
// find a key's node in O(1).
template <typename K>
class FifoPolicy final : public EvictionPolicy<K> {
public:
    // As in LruPolicy: the new key goes to the front, and if recording its
    // position in where_ throws, the node just pushed is removed again.
    void on_insert(const K& key) override {
        assert(!where_.contains(key));
        order_.push_front(key);
        try {
            where_.emplace(key, order_.begin());
        } catch (...) {
            order_.pop_front();
            throw;
        }
    }

    // Does nothing in a release build: a use never changes a key's place.
    // [[maybe_unused]] stops a warning about an unused parameter when the
    // assert, its only user, is compiled out (NDEBUG).
    void on_access([[maybe_unused]] const K& key) override {
        assert(where_.contains(key));  // tracked, but its age does not change
    }

    void on_erase(const K& key) noexcept override {
        const auto found = where_.find(key);
        assert(found != where_.end());
        order_.erase(found->second);
        where_.erase(found);
    }

    // The back of the list is the key inserted longest ago.
    [[nodiscard]] const K& victim() const noexcept override {
        assert(!order_.empty());
        return order_.back();
    }

    [[nodiscard]] std::size_t size() const noexcept override { return order_.size(); }

private:
    std::list<K> order_;  // newest first
    std::unordered_map<K, typename std::list<K>::iterator> where_;
};
// [/snippet:fifo]

}  // namespace evict
