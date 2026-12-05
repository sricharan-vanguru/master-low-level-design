#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <string_view>

namespace stats {

// [snippet:hit-counter]
// Thread safety: safe. Any number of threads may call any member at the
// same time. No record() is ever lost; once the recording threads have
// been joined, hits() is exact.
//
// The idea: the page-view count must agree with nothing else, so one
// std::atomic is all the protection it needs. No mutex, no lock.
class HitCounter {
public:
    // fetch_add(1) reads the value, adds one, and writes it back as one
    // indivisible step: no other thread can slip in between, so no
    // increment is lost. noexcept: it cannot throw.
    void record() noexcept { hits_.fetch_add(1); }
    // load() reads the current value; it is always a value the counter
    // really held. While other threads still record, it is already out of
    // date when it returns. [[nodiscard]] makes the compiler warn if a
    // caller ignores the result.
    [[nodiscard]] std::int64_t hits() const noexcept { return hits_.load(); }

private:
    // Starts at zero. Both calls above use the default memory order,
    // std::memory_order_seq_cst, the strongest and simplest one.
    std::atomic<std::int64_t> hits_{0};
};
// [/snippet:hit-counter]

// [snippet:summary]
// The figures for one endpoint, such as "/orders". A plain value: it has
// no lock of its own. Inside RequestStats it is guarded by that class's
// mutex; inside a Snapshot it is a private copy.
struct EndpointSummary {
    std::int64_t requests = 0;
    std::int64_t failures = 0;
    std::chrono::microseconds total_latency{0};  // sum over all requests

    // "= default" asks the compiler to write ==, comparing the three
    // members in order. The tests use it to compare a whole summary at once.
    friend bool operator==(const EndpointSummary&, const EndpointSummary&) = default;
};

// A copy of the statistics at one moment. It shares nothing with the
// RequestStats it came from, so it needs no lock.
struct Snapshot {
    std::int64_t requests = 0;  // across all endpoints
    std::int64_t failures = 0;  // across all endpoints
    // Endpoint name -> its figures, sorted by name. std::less<> (with empty
    // angle brackets) lets find() take a std::string_view directly,
    // without first building a std::string to compare against.
    std::map<std::string, EndpointSummary, std::less<>> endpoints;
};
// [/snippet:summary]

// [snippet:request-stats]
// Thread safety: safe. Any number of threads may call any member at the
// same time. Every member locks mutex_ for the whole time it reads or
// writes the guarded data, so no thread ever sees half of a record().
//
// Invariant (holds whenever mutex_ is not held): requests_ is the sum of
// every endpoint's requests, and failures_ the sum of their failures.
class RequestStats {
public:
    // Records one request to `endpoint`. The first request to a new
    // endpoint adds an entry to the map, which allocates and can throw;
    // if it throws, nothing at all was recorded. Wakes any waiting thread.
    void record(std::string_view endpoint, std::chrono::microseconds latency, bool failed);

    // A consistent copy: the totals and every endpoint at the same moment.
    // Returned by value, so the caller can read it with no lock.
    [[nodiscard]] Snapshot snapshot() const;

    // Blocks the calling thread until at least `count` requests have
    // been recorded. There is no time limit and no way to cancel: if the
    // count is never reached, the caller waits forever.
    void wait_for_requests(std::int64_t count) const;

private:
    mutable std::mutex mutex_;  // mutable: const members lock it too
    // Lets a thread sleep until record() says "something changed".
    // record() notifies it; wait_for_requests() waits on it, always
    // together with mutex_. Also mutable, because a const member waits on it.
    mutable std::condition_variable recorded_;

    // Guarded by mutex_.
    std::int64_t requests_ = 0;
    std::int64_t failures_ = 0;
    std::map<std::string, EndpointSummary, std::less<>> endpoints_;
};
// [/snippet:request-stats]

}  // namespace stats
