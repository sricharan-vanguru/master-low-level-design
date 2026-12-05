#pragma once

#include <cstddef>

namespace evict {

// [snippet:policy]
// Decides which key leaves a full cache. The cache tells its policy about
// every key it gains, uses, and loses, and asks it for a victim. A policy
// never sees a value, so one policy works for every value type.
//
// The cache keeps this contract, and every policy may rely on it:
// - on_insert(key): key is not tracked yet. Starts tracking it.
// - on_access(key): key is tracked. It was just read or overwritten.
// - on_erase(key):  key is tracked. Stops tracking it.
// - victim():       at least one key is tracked. Names the key to evict
//                   next, without forgetting it. The reference is valid
//                   until the policy next changes.
// on_insert and on_access may throw (they may allocate); if they do, the
// policy is unchanged. The others do not throw.
//
// K must be copyable and hashable with std::hash, and its hash and
// equality must not throw.
//
// `template <typename K>` makes this a pattern for a family of classes:
// EvictionPolicy<std::string> for string keys, EvictionPolicy<int> for
// int keys, and so on. `K` is filled in where the policy is used.
template <typename K>
class EvictionPolicy {
public:
    // A virtual destructor, because the cache deletes a concrete policy
    // (LruPolicy, say) through a pointer to this base class. Without it,
    // that delete is undefined behaviour (in practice its list and map leak).
    virtual ~EvictionPolicy() = default;

    // `= 0` makes each of these "pure virtual": this class has no code
    // for it, and every concrete policy must supply its own. A call
    // through an EvictionPolicy pointer runs the concrete policy's
    // version. noexcept is a promise that the function never throws.
    virtual void on_insert(const K& key) = 0;
    virtual void on_access(const K& key) = 0;
    virtual void on_erase(const K& key) noexcept = 0;
    // Returns a reference to the policy's own copy of the key, not a new
    // copy; see the contract above for how long it may be used.
    [[nodiscard]] virtual const K& victim() const noexcept = 0;
    // How many keys the policy tracks; the cache checks it equals its own
    // size (INV-2).
    [[nodiscard]] virtual std::size_t size() const noexcept = 0;

protected:
    // Protected: only a derived policy can construct, copy, or assign the
    // base part. Outside code cannot copy a policy through an
    // EvictionPolicy reference, which would copy only the base part and
    // lose the derived data ("slicing").
    EvictionPolicy() = default;
    EvictionPolicy(const EvictionPolicy&) = default;
    EvictionPolicy& operator=(const EvictionPolicy&) = default;
};
// [/snippet:policy]

}  // namespace evict
