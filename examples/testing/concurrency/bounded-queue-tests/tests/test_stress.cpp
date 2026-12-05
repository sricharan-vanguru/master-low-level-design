// A stress test: many threads, many rounds, and checks of what must be
// true however the threads were interleaved. It can find bugs nobody
// thought to script, but only in the interleavings that happen to occur.

#include "bounded_queue.hpp"

#include <lld_test.hpp>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <latch>
#include <thread>
#include <vector>

using shipping::BoundedQueue;

// [snippet:stress]
// `namespace {` keeps these helpers private to this file.
namespace {

constexpr int producers = 4;
constexpr int consumers = 3;
constexpr int per_producer = 500;
constexpr int rounds = 20;

// What one round saw, gathered after every thread has been joined.
struct RoundResult {
    std::vector<std::vector<int>> received;  // one list per consumer
    int stopped_early = 0;                   // consumers told "closed" before close()
};

// One round: 4 producers push 500 numbers each into a queue with room for
// 4, while 3 consumers pop until the queue is closed. Every thread is
// joined before it returns. Producer p pushes p * 500 to p * 500 + 499, so
// every number is different and number / 500 says who pushed it.
RoundResult run_round() {
    BoundedQueue<int> queue(4);  // small, so threads block often
    RoundResult result;
    // One empty list per consumer, made before any thread starts, so the
    // outer vector never grows (and never moves the lists) while they run.
    result.received.resize(consumers);
    // Both atomic: threads read or change them while others run.
    std::atomic<bool> closing{false};
    std::atomic<int> stopped_early{0};
    // A latch counts down from 7. Each thread calls arrive_and_wait(),
    // which counts one down and blocks until the count reaches 0, so no
    // thread starts work until all 7 have been created.
    std::latch start(producers + consumers);  // every thread starts at once
    // This scope owns the consumer threads. A jthread joins in its
    // destructor, so the closing brace waits for every consumer to finish,
    // and every local variable above is still alive while they run.
    {
        std::vector<std::jthread> threads;
        for (std::size_t c = 0; c < consumers; ++c) {
            // emplace_back starts a thread running the lambda. `&` captures
            // everything else by reference; `&mine = result.received[c]`
            // names this consumer's own list. Each consumer writes only its
            // own list, so the lists need no lock.
            threads.emplace_back([&, &mine = result.received[c]] {
                start.arrive_and_wait();
                // The loop's condition declares `item`: the loop runs while
                // pop() returns a value, and stops at std::nullopt, which
                // means closed and empty. *item reads the int.
                while (const auto item = queue.pop()) {
                    mine.push_back(*item);
                }
                // `closing` is set just before close(). If a consumer was
                // told "closed" while it was still false, the queue lied.
                if (!closing) ++stopped_early;
            });
        }
        // An inner scope for the producers: its closing brace joins
        // them all, so the code after it runs only when every item has been
        // pushed.
        {
            std::vector<std::jthread> senders;
            for (int p = 0; p < producers; ++p) {
                // `p` is captured by value: each producer keeps its own
                // number, while the loop variable moves on.
                senders.emplace_back([&, p] {
                    start.arrive_and_wait();
                    for (int i = 0; i < per_producer; ++i) {
                        // push returns false only once the queue is closed,
                        // and it is not closed until every producer is done.
                        static_cast<void>(queue.push(p * per_producer + i));
                    }
                });
            }
        }  // every producer has finished
        // Producers done: mark the close as expected, then close. Consumers
        // drain what is left and then get std::nullopt.
        closing = true;
        queue.close();
    }  // every consumer has stopped
    // Reads the atomic count into the plain int.
    result.stopped_early = stopped_early;
    return result;
}

}  // namespace

// Runs 20 rounds and checks, for each one, what must hold whatever the
// interleaving: every number arrives exactly once, each consumer saw each
// producer's numbers in increasing order, and no consumer stopped early.
// All checks run here, on the test's thread, after the round's threads are
// joined.
LLD_TEST(many_threads_lose_nothing_duplicate_nothing_and_keep_order) {
    for (int round = 0; round < rounds; ++round) {
        const RoundResult result = run_round();
        std::vector<int> all;
        bool in_order = true;
        for (const std::vector<int>& mine : result.received) {
            // Append this consumer's list to `all`.
            all.insert(all.end(), mine.begin(), mine.end());
            std::vector<int> last(producers, -1);  // per producer, the last item seen
            for (const int item : mine) {
                // item / per_producer is the producer's index, 0 to 3.
                // Within one consumer, each producer's numbers must rise.
                // `in_order && ...` keeps it false once it is false.
                in_order = in_order && item > last[static_cast<std::size_t>(item / per_producer)];
                last[static_cast<std::size_t>(item / per_producer)] = item;
            }
        }
        // Sorted, exactly 2'000 numbers that are 0, 1, 2, ... in turn
        // means none was lost and none came twice.
        std::sort(all.begin(), all.end());
        bool each_once = all.size() == std::size_t{producers * per_producer};
        for (std::size_t i = 0; each_once && i < all.size(); ++i) {
            each_once = all[i] == static_cast<int>(i);
        }
        LLD_CHECK(each_once);
        LLD_CHECK(in_order);
        LLD_CHECK_EQ(result.stopped_early, 0);
    }
}
// [/snippet:stress]
