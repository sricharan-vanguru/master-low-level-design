#pragma once

#include <cassert>
#include <cstddef>
#include <list>
#include <unordered_map>

#include "eviction_policy.hpp"

namespace evict {

// [snippet:lru]
// Least recently used: evicts the key that has gone longest without an
// insert or an access. Every operation is O(1) on average.
//
// order_ is a list with the most recently used key at the front, so the
// victim is at the back. where_ finds a key's node in the list, so an
// access can move that node to the front without searching. A list node
// never moves in memory, so the iterators in where_ stay valid while
// other nodes come and go, and splice moves a node without copying it.
//
// `final` means no class may derive from LruPolicy. `override` on each
// member asks the compiler to check that it really replaces a virtual
// function of EvictionPolicy (a typo would otherwise make a new function).
template <typename K>
class LruPolicy final : public EvictionPolicy<K> {
public:
    // A new key is the most recently used one: it goes to the front.
    void on_insert(const K& key) override {
        // assert checks the cache's promise in a debug build, and does
        // nothing in a release build (NDEBUG). It is not error handling.
        assert(!where_.contains(key));
        order_.push_front(key);  // may throw: nothing has changed
        try {
            // order_.begin() is an iterator to the node just pushed: the
            // map remembers where that key lives in the list.
            where_.emplace(key, order_.begin());
        } catch (...) {
            order_.pop_front();  // undo, so a throw leaves no trace
            throw;
        }
    }

    // A used key becomes the most recently used: move its node to the
    // front. found->second is the key's list iterator, saved by on_insert.
    void on_access(const K& key) override {
        const auto found = where_.find(key);
        assert(found != where_.end());
        // splice(where to, from which list, which node): unhooks that one
        // node and hooks it in before order_.begin(). Same list, so the
        // node, its key, and the saved iterator all stay as they are.
        order_.splice(order_.begin(), order_, found->second);  // does not throw
    }

    // Removes the key's node from the list, then its map entry. The order
    // matters: found->second is read before the map entry holding it goes.
    void on_erase(const K& key) noexcept override {
        const auto found = where_.find(key);
        assert(found != where_.end());
        order_.erase(found->second);
        where_.erase(found);
    }

    // The back of the list is the key used longest ago. The reference is
    // to the key stored in that list node; the contract promises it only
    // until the policy next changes, so the cache copies it first.
    [[nodiscard]] const K& victim() const noexcept override {
        assert(!order_.empty());
        return order_.back();
    }

    [[nodiscard]] std::size_t size() const noexcept override { return order_.size(); }

private:
    std::list<K> order_;  // most recently used first
    // Key -> the position of that key's node in order_. `typename` tells
    // the compiler that std::list<K>::iterator names a type; it is needed
    // because the type depends on the template parameter `K`.
    std::unordered_map<K, typename std::list<K>::iterator> where_;
};
// [/snippet:lru]

}  // namespace evict
