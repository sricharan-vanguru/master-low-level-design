#include "recent_ids.hpp"

#include <stdexcept>

namespace pay {

RecentIds::RecentIds(std::size_t capacity) : capacity_(capacity) {
    if (capacity == 0) {
        throw std::invalid_argument("RecentIds needs room for one id");
    }
}

// [snippet:first-time]
// Three steps: try to add the id to the set (which also says whether it is
// new), add it to the end of the deque, then forget the oldest id if the
// window is now over capacity. Only the first two steps can throw (both
// copy the string, which can run out of memory), and each leaves things as
// they were if it does, so the whole call gives the strong guarantee.
bool RecentIds::first_time(const std::string& id) {
    // insert returns a pair: an iterator, and a bool that is true only if
    // the id was not there and has now been added. If insert throws, the
    // set is unchanged: the standard promises that for a one-element insert.
    if (!seen_.insert(id).second) {
        return false;  // a repeat
    }
    try {
        // If push_back throws, the deque is unchanged (a standard promise
        // for adding at either end), but the set already has the id.
        order_.push_back(id);
    } catch (...) {
        // catch (...) catches any exception. Erasing by key does not throw
        // here, so the undo itself cannot fail; then `throw;` passes the
        // original exception on to the caller.
        seen_.erase(id);  // undo, so the two containers still agree
        throw;
    }
    // At most one id over the limit, since each call adds at most one. The
    // oldest is never the new id: the capacity is at least 1, so being over
    // it means the deque holds at least two ids, and the new one, pushed at
    // the back, appears only once (it was not in the set, so not here).
    if (order_.size() > capacity_) {
        // front() is the deque's copy of the oldest id; the set's copy is
        // erased first, while that reference is still valid, then the
        // deque's copy goes. Neither step can throw.
        seen_.erase(order_.front());  // forget the oldest
        order_.pop_front();
    }
    return true;
}
// [/snippet:first-time]

}  // namespace pay
