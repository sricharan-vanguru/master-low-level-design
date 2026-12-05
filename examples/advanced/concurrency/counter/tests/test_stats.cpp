#include "request_stats.hpp"

#include <lld_test.hpp>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <latch>
#include <string>
#include <thread>
#include <vector>

using namespace stats;
using namespace std::chrono_literals;

// The test harness is not thread safe, so the threads in these tests
// only record what they saw; every LLD_CHECK runs on the main thread
// after the other threads have joined.

LLD_TEST(one_thread_records_and_reads_back) {
    RequestStats stats;
    stats.record("/orders", 100us, false);
    stats.record("/orders", 300us, true);
    stats.record("/search", 50us, false);

    const Snapshot now = stats.snapshot();
    LLD_CHECK_EQ(now.requests, 3);
    LLD_CHECK_EQ(now.failures, 1);
    LLD_CHECK(now.endpoints.at("/orders") == (EndpointSummary{2, 1, 400us}));
    LLD_CHECK(now.endpoints.at("/search") == (EndpointSummary{1, 0, 50us}));
}

// [snippet:concurrent-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) records one
// if the two values are not equal, and prints both. They come from the
// site's small test header, lld_test.hpp, and must run on the main thread.

// Sets up 8 threads that each record 5,000 requests at once, then proves
// that all 40,000 arrived: no record() was lost to a race.
LLD_TEST(no_record_is_lost_when_threads_record_at_once) {
    RequestStats stats;
    HitCounter hits;
    {
        std::vector<std::jthread> writers;
        for (int t = 0; t < 8; ++t) {
            writers.emplace_back([&stats, &hits, t] {
                for (int i = 0; i < 5000; ++i) {
                    // Spreads the records over "/e0", "/e1", and "/e2", so
                    // threads also race to create the same new endpoints.
                    // Every tenth record (i = 0, 10, 20, ...) fails: 500 each.
                    stats.record("/e" + std::to_string((t + i) % 3), 1us, i % 10 == 0);
                    hits.record();
                }
            });
        }
    }  // joined
    // Every writer has finished. 8 times 5,000 = 40,000 requests, and
    // 8 times 500 = 4,000 failures, whatever order the threads ran in.
    const Snapshot now = stats.snapshot();
    LLD_CHECK_EQ(now.requests, 40'000);
    LLD_CHECK_EQ(now.failures, 4'000);
    LLD_CHECK_EQ(hits.hits(), 40'000);
}

// Sets up one reader taking snapshots as fast as it can while 4 writers
// record. Checks that every snapshot it took agrees with itself: its totals
// equal the sum of its endpoints. With one atomic per number, as in TornStats,
// this is the check that could catch a torn read.
LLD_TEST(every_snapshot_is_consistent_while_others_write) {
    RequestStats stats;
    // Written by the reader thread, read by the main thread after the join.
    std::atomic<int> inconsistent{0};
    std::atomic<int> snapshots{0};
    // A std::latch is a one-time gate with a counter, here 1. wait()
    // blocks until count_down() has brought the counter to zero.
    std::latch reader_started{1};
    {
        // A std::jthread whose body takes a std::stop_token can be asked to
        // stop: `stop` reports whether someone has called request_stop().
        // [&] captures everything used inside by reference.
        std::jthread reader([&](std::stop_token stop) {
            reader_started.count_down();  // tells the main thread "running"
            // do ... while runs the body at least once, so even if the stop
            // request comes early, at least one snapshot is checked.
            do {
                const Snapshot now = stats.snapshot();
                std::int64_t requests = 0;
                std::int64_t failures = 0;
                // Adds up the endpoints in this copy; entry.second is the
                // EndpointSummary part of each (name, summary) entry.
                for (const auto& entry : now.endpoints) {
                    requests += entry.second.requests;
                    failures += entry.second.failures;
                }
                if (requests != now.requests || failures != now.failures) {
                    inconsistent.fetch_add(1);
                }
                snapshots.fetch_add(1);
            } while (!stop.stop_requested());
        });
        reader_started.wait();  // the writers start only once the reader runs
        {
            std::vector<std::jthread> writers;
            for (int t = 0; t < 4; ++t) {
                writers.emplace_back([&stats, t] {
                    for (int i = 0; i < 5000; ++i) {
                        // Even threads write "/a", odd threads "/b"; every
                        // seventh record fails.
                        stats.record(t % 2 == 0 ? "/a" : "/b", 1us, i % 7 == 0);
                    }
                });
            }
        }  // writers joined; the reader's jthread asks it to stop, then joins
    }  // (that happens here, when `reader` is destroyed)
    // Zero snapshots disagreed with themselves, and at least one was taken.
    LLD_CHECK_EQ(inconsistent.load(), 0);
    LLD_CHECK(snapshots.load() > 0);
}
// [/snippet:concurrent-tests]

// [snippet:wait-test]
// Sets up a thread that waits for 100 requests, then records them from
// the main thread. Proves the waiter is woken when the 100th arrives: no
// wakeup is lost. If it were, this test would hang instead of failing.
LLD_TEST(a_waiting_thread_wakes_when_the_count_is_reached) {
    RequestStats stats;
    std::atomic<bool> woke{false};
    // A plain integer is safe here: joining the waiter makes its write
    // visible to the main thread, and nobody reads it before the join.
    std::int64_t seen = 0;  // written by the waiter, read after it joins
    {
        // This body takes no std::stop_token, so the jthread's stop request
        // at the end of the block cannot cut the wait short.
        std::jthread waiter([&stats, &woke, &seen] {
            stats.wait_for_requests(100);  // sleeps until 100 are recorded
            seen = stats.snapshot().requests;
            woke.store(true);
        });
        std::this_thread::sleep_for(20ms);  // give the waiter time to fall asleep
        // Each record() notifies; only the 100th makes the condition true.
        for (int i = 0; i < 100; ++i) {
            stats.record("/x", 1us, false);
        }
    }  // joined: if the waiter never woke, this would never finish
    LLD_CHECK(woke.load());
    LLD_CHECK(seen >= 100);
}
// [/snippet:wait-test]

LLD_TEST(waiting_for_a_count_already_reached_returns_at_once) {
    RequestStats stats;
    stats.record("/x", 1us, false);
    stats.wait_for_requests(1);
    stats.wait_for_requests(0);
    LLD_CHECK_EQ(stats.snapshot().requests, 1);
}
