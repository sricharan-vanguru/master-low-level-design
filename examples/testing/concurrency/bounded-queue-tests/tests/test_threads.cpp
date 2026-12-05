// Tests with real threads that are still deterministic: each waits for a
// state the queue reports, not for time to pass. Checks run only on the
// test's own thread, never inside a worker, because the harness is not
// thread-safe.

#include "bounded_queue.hpp"
#include "eventually.hpp"

#include <lld_test.hpp>

#include <atomic>
#include <optional>
#include <thread>

using shipping::BoundedQueue;
using shipping::testing::eventually;

// [snippet:thread-tests]
// Real threads and the real std::condition_variable. Two threads run here:
// the test's own thread, which does every check, and one worker.
//
// Proves that push() on a full queue blocks, and that one pop() lets it
// finish and queue its item.
LLD_TEST(a_producer_blocks_while_the_queue_is_full) {
    BoundedQueue<int> queue(2);
    LLD_CHECK(queue.push(1));
    LLD_CHECK(queue.push(2));  // full now
    // Written by the producer while the test thread may be reading it, so
    // it must be atomic: a plain bool here would be a data race.
    std::atomic<bool> returned{false};
    // std::jthread starts a thread running the lambda at once. [&] gives
    // it `queue` and `returned` by reference; both are declared above, so
    // they outlive the thread, which is joined before the test ends.
    // The producer thread: push 3, which blocks while the queue is full,
    // then record that push came back.
    std::jthread producer([&] {
        static_cast<void>(queue.push(3));
        returned = true;
    });

    // Counted as waiting means inside push(), so it cannot have returned.
    LLD_CHECK(eventually([&] { return queue.stats().waiting_producers == 1; }));
    LLD_CHECK(!returned);

    // Taking an item makes room and notifies not_full_, waking the producer.
    LLD_CHECK(queue.pop() == 1);  // room for one
    // join() waits for the producer thread to finish: push(3) has returned
    // and `returned` is true by the time it comes back.
    producer.join();
    LLD_CHECK(returned);
    LLD_CHECK_EQ(queue.stats().size, 2u);  // 2 and 3
}

// Proves that close() wakes a consumer blocked in pop() on an empty queue,
// and that it comes back with std::nullopt.
LLD_TEST(close_wakes_a_consumer_blocked_on_an_empty_queue) {
    BoundedQueue<int> queue(2);
    std::optional<int> received = 0;  // written by the consumer, read after the join
    // `received` starts as 0, not empty, so an empty value afterwards can only have
    // come from pop(). A plain optional is safe because the test reads it
    // only after join(), which makes the thread's writes visible.
    // The consumer thread: pop, which blocks because the queue is empty.
    std::jthread consumer([&] { received = queue.pop(); });

    LLD_CHECK(eventually([&] { return queue.stats().waiting_consumers == 1; }));
    // The consumer is known to be blocked, so this tests the wakeup.
    queue.close();
    consumer.join();
    LLD_CHECK(!received.has_value());
}
// [/snippet:thread-tests]
