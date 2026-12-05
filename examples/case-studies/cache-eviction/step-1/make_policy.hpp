#pragma once

#include <memory>
#include <stdexcept>
#include <string_view>

#include "eviction_policy.hpp"
#include "fifo_policy.hpp"
#include "lfu_policy.hpp"
#include "lru_policy.hpp"

namespace evict {

// [snippet:make-policy]
// The policies a configuration can name. `enum class` keeps the names
// inside the type (PolicyKind::lru) and stops them mixing with ints.
enum class PolicyKind { lru, lfu, fifo };

// The one place that knows every policy, so a cache built from a
// configuration file does not need to. Returns a new policy on the heap,
// owned by the std::unique_ptr; std::make_unique<LruPolicy<K>>() creates
// it, and the pointer converts to a pointer to the EvictionPolicy base.
// The caller hands it to the Cache constructor, which takes ownership.
// Each case returns, so the switch needs no break. Throws
// std::invalid_argument for a value that is not one of the three
// (possible only through a cast), and std::bad_alloc if memory runs out.
template <typename K>
[[nodiscard]] std::unique_ptr<EvictionPolicy<K>> make_policy(PolicyKind kind) {
    switch (kind) {
        case PolicyKind::lru: return std::make_unique<LruPolicy<K>>();
        case PolicyKind::lfu: return std::make_unique<LfuPolicy<K>>();
        case PolicyKind::fifo: return std::make_unique<FifoPolicy<K>>();
    }
    throw std::invalid_argument("unknown eviction policy");
}

// Turns a name from configuration into a PolicyKind. Throws
// std::invalid_argument for a name that is not "lru", "lfu", or "fifo".
// std::string_view looks at the caller's characters without copying them;
// `name == "lru"` compares the characters. inline lets this function be
// defined in a header that several .cpp files include.
[[nodiscard]] inline PolicyKind policy_kind(std::string_view name) {
    if (name == "lru") return PolicyKind::lru;
    if (name == "lfu") return PolicyKind::lfu;
    if (name == "fifo") return PolicyKind::fifo;
    throw std::invalid_argument("unknown eviction policy");
}
// [/snippet:make-policy]

}  // namespace evict
