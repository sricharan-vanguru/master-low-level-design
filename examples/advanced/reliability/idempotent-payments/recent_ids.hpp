#pragma once

#include <cstddef>
#include <deque>
#include <string>
#include <unordered_set>

namespace pay {

// [snippet:recent-ids]
// Remembers the last `capacity` message ids, to ignore repeats of
// messages that are delivered "at least once". Memory stays bounded; the
// price is that a repeat arriving after `capacity` newer messages is not
// recognized. Thread safety: not safe.
class RecentIds {
public:
    // Throws std::invalid_argument for a capacity of 0, which could
    // remember nothing.
    explicit RecentIds(std::size_t capacity);

    // True the first time an id is seen, and remembers it; false for a
    // repeat. Strong guarantee: if it throws, nothing was remembered.
    [[nodiscard]] bool first_time(const std::string& id);

private:
    // Invariant: both containers hold exactly the same ids, at most
    // capacity_ of them. The set answers "seen before?" quickly (on average
    // in constant time); the deque knows which id is the oldest.
    std::unordered_set<std::string> seen_;
    std::deque<std::string> order_;  // the same ids, oldest first, for forgetting
    std::size_t capacity_;
};
// [/snippet:recent-ids]

}  // namespace pay
