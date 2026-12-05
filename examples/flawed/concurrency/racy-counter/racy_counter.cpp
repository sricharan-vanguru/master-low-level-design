// FLAWED: compiled so the page shows code that really builds, but never
// run as a test. RacyCounter has a data race, which is undefined
// behavior. TornStats has no data race, but a reader can see its two
// numbers disagree.
#include <atomic>
#include <cstdint>
#include <iostream>
#include <thread>
#include <vector>

// [snippet:racy]
class RacyCounter {  // FLAWED: a page-view counter that many threads share
public:
    void record() { ++hits_; }  // read, add one, write: three steps
    // record() is where it goes wrong. main() has four threads call it on
    // the same object at once, and nothing (no mutex, no std::atomic)
    // orders their accesses to hits_. Two threads can both read the same
    // old value, both add one, and both write the same new value: one
    // count is lost. That is a data race, which C++ calls undefined
    // behavior: the compiler may assume no other thread touches hits_, so
    // it may keep it in a register or merge increments, and the final
    // number can be anything.
    // Reading hits_ while a thread is still in record() would race too.
    // main() reads it only after every thread is joined, so that read races
    // with nothing, but the earlier races mean no particular total is promised.
    std::int64_t hits() const { return hits_; }

private:
    std::int64_t hits_ = 0;  // shared by every thread, guarded by nothing
};
// [/snippet:racy]

// [snippet:torn]
// FLAWED, in a different way: the first "fix", one std::atomic per number.
// Every single access is now safe, so there is no data race and no lost
// count. But the rule that matters, "never more failures than requests",
// is about two numbers together, and nothing lets a reader see both at
// the same moment. The two atomics are two separate pieces of data.
class TornStats {
public:
    // Counts one request, and a failure if it failed. Each fetch_add(1)
    // reads, adds one, and writes as one indivisible step. The request is
    // counted first, so at any single moment failures <= requests.
    void record(bool failed) {
        requests_.fetch_add(1);
        if (failed) {
            failures_.fetch_add(1);  // a second, separate step
        }
    }
    // Each load is safe on its own; the pair is not read at one moment.
    // Where it goes wrong: a caller that calls requests() and then
    // failures() makes two reads at two moments. If writers record more
    // failed requests in between, the caller gets the old request total
    // and a newer, larger failure total: more failures than requests, a
    // pair of values that never existed together.
    std::int64_t requests() const { return requests_.load(); }
    std::int64_t failures() const { return failures_.load(); }

private:
    // {0} starts each counter at zero. Two atomics, and no lock that
    // covers both of them.
    std::atomic<std::int64_t> requests_{0};
    std::atomic<std::int64_t> failures_{0};
};
// [/snippet:torn]

int main() {
    RacyCounter counter;
    {
        std::vector<std::jthread> threads;
        for (int t = 0; t < 4; ++t) {
            threads.emplace_back([&counter] {
                for (int i = 0; i < 1'000'000; ++i) {
                    counter.record();
                }
            });
        }
    }
    std::cout << "racy counter: " << counter.hits() << " of 4000000\n";

    TornStats stats;
    int torn = 0;
    {
        std::jthread writer([&stats] {
            for (int i = 0; i < 1'000'000; ++i) {
                stats.record(true);  // every request fails
            }
        });
        for (int i = 0; i < 1'000'000; ++i) {
            // record() counts the request before the failure, so at any
            // single moment failures <= requests. Two separate loads are
            // two moments, and more failures may be recorded in between.
            const std::int64_t requests = stats.requests();
            const std::int64_t failures = stats.failures();
            if (failures > requests) {
                ++torn;
            }
        }
    }
    std::cout << "torn reads: " << torn << " of 1000000\n";
}
