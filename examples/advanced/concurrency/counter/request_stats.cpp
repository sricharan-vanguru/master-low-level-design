#include "request_stats.hpp"

#include <utility>

namespace stats {

// [snippet:record]
// Adds one request to the endpoint's figures and to the totals, as one
// step that no other thread can see half of. Called by every handler
// thread at once. The idea: lock mutex_, find or create the endpoint,
// change every number, unlock, and only then wake the waiting threads.
void RequestStats::record(std::string_view endpoint, std::chrono::microseconds latency,
                          bool failed) {
    {  // this inner block is the lock's scope: mutex_ is held only inside it
        // Locks mutex_ now (waiting if another thread holds it) and unlocks
        // it when `lock` is destroyed at the closing brace, on every path
        // out, including an exception.
        const std::scoped_lock lock(mutex_);
        // find() takes the string_view directly, thanks to std::less<>.
        // It returns an iterator to the entry, or end() if there is none.
        auto found = endpoints_.find(endpoint);
        if (found == endpoints_.end()) {
            // The only step that can throw, and it comes before any change.
            // std::string(endpoint) copies the characters: the map must own
            // its key, while the view may point into the caller's string.
            // emplace returns a pair (iterator, inserted?); .first is the
            // iterator to the new entry.
            found = endpoints_.emplace(std::string(endpoint), EndpointSummary{}).first;
        }
        // A reference to the summary inside the map, so the changes below
        // update the map itself, not a copy. found->second is the value
        // part of the (name, summary) entry.
        EndpointSummary& summary = found->second;
        // From here on nothing can throw: plain additions only. The totals
        // and the endpoint change together, so the invariant holds again
        // by the time the lock is released.
        ++summary.requests;
        summary.total_latency += latency;
        ++requests_;
        if (failed) {
            ++summary.failures;
            ++failures_;
        }
    }  // unlocked here, before waking anyone
    recorded_.notify_all();
}
// [/snippet:record]

// [snippet:snapshot]
// Copies all the guarded data into a new Snapshot while holding the lock,
// so the copy shows one moment: no record() can run halfway through it.
// Copying the map allocates and can throw; then the lock is released on
// the way out and nothing has changed.
Snapshot RequestStats::snapshot() const {
    const std::scoped_lock lock(mutex_);
    // The returned Snapshot is built before `lock` is destroyed, so all
    // three copies are made while mutex_ is still held. The caller gets
    // its own map, which no other thread can touch.
    return Snapshot{requests_, failures_, endpoints_};  // copies while locked
}
// [/snippet:snapshot]

// [snippet:wait]
// Sleeps until at least `count` requests have been recorded. It returns
// at once if they already have. It has no time limit.
void RequestStats::wait_for_requests(std::int64_t count) const {
    // unique_lock, not scoped_lock: wait() must be able to unlock the mutex
    // and lock it again, and only a unique_lock lets it do that.
    std::unique_lock lock(mutex_);
    // wait() unlocks while it sleeps and locks again before it returns. It
    // can wake for no reason, so it checks the condition each time.
    // The lambda is the condition. [&] lets it read `count` and, through
    // `this`, requests_. wait() only ever calls it with mutex_ locked, so
    // reading requests_ there is safe. The call means:
    //     while (!(requests_ >= count)) { unlock, sleep until woken, relock }
    // with "unlock and start sleeping" done as one step, so a notify_all()
    // cannot slip in between and be missed.
    recorded_.wait(lock, [&] { return requests_ >= count; });
}  // wait() returned with mutex_ locked; `lock` unlocks it here
// [/snippet:wait]

}  // namespace stats
