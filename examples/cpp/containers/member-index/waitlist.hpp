// CPP-12 example: a first-come, first-served waitlist for one book.
//
// Ownership: owns copies of the member IDs.
// Thread safety: none; one thread at a time, or external locking.
#pragma once

#include <deque>
#include <optional>
#include <set>
#include <string>

namespace lld::containers {

// [snippet:waitlist]
// A queue of member IDs for one book: first to join is first to be served,
// and nobody can be in the queue twice. Two containers hold the same IDs:
// the deque remembers the order, the set answers "already waiting?" fast.
// Invariant: queue_ and waiting_ contain the same IDs; no ID appears twice.
class Waitlist {
public:
    // O(log n) comparisons. Returns false if the member is already waiting.
    bool join(const std::string& member_id) {
        // insert returns a pair: .first points at the element, .second is
        // true if it was newly added and false if the ID was already there.
        // So this one call both checks for a duplicate and records the ID.
        if (!waiting_.insert(member_id).second) return false;
        try {
            queue_.push_back(member_id);
        } catch (...) {
            // The queue could not grow: take the ID out of the set again so
            // the two containers still agree, then pass the exception on.
            waiting_.erase(member_id);
            throw;
        }
        return true;
    }

    // O(log n). Removes and returns the member who has waited longest.
    // Returns an empty std::optional (std::nullopt) when nobody is waiting.
    std::optional<std::string> next() {
        if (queue_.empty()) return std::nullopt;
        // Move the ID out of the front element instead of copying it. That
        // leaves the front element moved-from (valid, but with no value to
        // rely on), which is fine because it is removed on the next line.
        std::string front = std::move(queue_.front());
        queue_.pop_front();  // O(1) at the front: why this is a deque
        waiting_.erase(front);  // keep the set in step with the queue
        return front;  // wrapped in a std::optional on the way out
    }

    [[nodiscard]] bool is_waiting(const std::string& member_id) const {
        return waiting_.count(member_id) != 0;  // O(log n)
    }
    [[nodiscard]] std::size_t size() const noexcept { return queue_.size(); }

private:
    std::deque<std::string> queue_;  // arrival order
    std::set<std::string> waiting_;  // fast "already waiting?" check
};
// [/snippet:waitlist]

}  // namespace lld::containers
