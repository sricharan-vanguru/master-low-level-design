// Two uses of the step 2 cache. First a session cache whose entries
// expire, driven by a manual clock so the output is exact. Then one
// cache shared by four threads; only facts that hold for every thread
// schedule are printed.

#include <chrono>
#include <iostream>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "cache.hpp"
#include "clock.hpp"
#include "make_policy.hpp"
#include "synchronized_cache.hpp"

using namespace evict;
using namespace std::chrono_literals;

namespace {

void print(const char* what, const std::optional<std::string>& got) {
    std::cout << what << ": " << (got ? *got : "(miss)") << '\n';
}

// [snippet:demo-ttl]
// A cache of 2 under LRU, with a session that expires and a setting that
// does not. 30min and 29min are std::chrono durations, written with the
// literals from `using namespace std::chrono_literals`. The clock is
// declared before the cache, so it is destroyed after it: the clock
// outlives the cache, as the cache requires.
void sessions_demo() {
    ManualClock clock;
    Cache<std::string, std::string> sessions(2, make_policy<std::string>(PolicyKind::lru), clock);
    sessions.put("s-101", "token-a", 30min);  // deadline: 30 min after the start
    sessions.put("config", "dark-mode");  // no ttl: never expires
    clock.advance(29min);
    print("s-101 after 29 min", sessions.get("s-101"));  // also makes config the LRU victim
    clock.advance(1min);  // now exactly 30 min: s-101's deadline has come
    // The cache is full (2 of 2). put first removes the expired s-101,
    // which leaves room, so the LRU victim, config, is not touched.
    const auto evicted = sessions.put("s-102", "token-b", 30min);
    std::cout << "put s-102 after 30 min: evicted " << (evicted ? *evicted : "nothing") << '\n';
    print("s-101", sessions.get("s-101"));    // a miss: already removed by that put
    print("config", sessions.get("config"));  // a hit: it never expires
    const CacheStats stats = sessions.stats();
    std::cout << "hits " << stats.hits << ", misses " << stats.misses << ", evictions "
              << stats.evictions << ", expirations " << stats.expirations << '\n';
}
// [/snippet:demo-ttl]

// [snippet:demo-threads]
// Four threads share one cache of 64 pages. Each thread asks for pages 0 to
// 49, twice over, with get_or_load, so 4 x 2 x 50 = 400 lookups in all.
// Which thread loads which page depends on timing, so only facts that do
// not are printed: every lookup is a hit or a miss, the 50 pages fit in
// 64 so all of them are held, and the invariants hold.
void shared_demo() {
    const SteadyClock clock;  // the real clock: now() is safe from any thread
    SynchronizedCache<int, std::string> pages(64, make_policy<int>(PolicyKind::lfu), clock);
    {
        // A std::jthread starts running its function at once, and joins
        // (waits for it to finish) when it is destroyed. The vector, and
        // so every thread, is destroyed at the closing brace of this
        // block, so all four have finished before the stats are read.
        std::vector<std::jthread> threads;
        for (int t = 0; t < 4; ++t) {
            // [&pages]: each thread uses the one shared cache by reference.
            // The cache outlives the threads, which end inside this block.
            threads.emplace_back([&pages] {
                for (int round = 0; round < 2; ++round) {
                    for (int id = 0; id < 50; ++id) {
                        // The inner lambda is the load: it builds the page
                        // for a key that missed.
                        static_cast<void>(
                            pages.get_or_load(id, [](int key) { return "page " + std::to_string(key); }));
                    }
                }
            });
        }
    }
    const CacheStats stats = pages.stats();
    std::cout << "4 threads, 400 lookups: hits + misses = " << stats.hits + stats.misses << ", "
              << pages.size() << " pages held, invariants "
              << (pages.invariants_hold() ? "hold" : "BROKEN") << '\n';
}
// [/snippet:demo-threads]

}  // namespace

int main() {
    sessions_demo();
    shared_demo();
}
