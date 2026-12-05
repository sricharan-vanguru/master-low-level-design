#include "bounded_queue.hpp"
#include "slots.hpp"

#include <lld_test.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <latch>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace std::chrono_literals;
using flow::BoundedQueue;
using flow::PushResult;
using flow::WhenFull;

// [snippet:policy-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) records one
// if the two values are not equal, and prints both. They come from the
// site's small test header, lld_test.hpp, and must run on the main thread.
//
// queue.pop() == 1 compares a std::optional<int> with an int: it is true
// only if the optional holds a value and that value is 1.

// Sets up a full queue with room for two. Proves a third push is refused
// at once and counted, and that a pop makes room for a push again.
LLD_TEST(reject_refuses_when_full_and_accepts_again_after_a_pop) {
    BoundedQueue<int> queue(2, WhenFull::reject);
    LLD_CHECK(queue.push(1) == PushResult::accepted);
    LLD_CHECK(queue.push(2) == PushResult::accepted);
    LLD_CHECK(queue.push(3) == PushResult::rejected);
    LLD_CHECK(queue.pop() == 1);
    LLD_CHECK(queue.push(4) == PushResult::accepted);
    LLD_CHECK_EQ(queue.stats().rejected, 1u);
}

// Pushes 1 to 5 into room for three. Proves the two oldest, 1 and 2, were
// dropped and counted, and that 3, 4, and 5 remain, oldest first.
LLD_TEST(drop_oldest_keeps_the_newest_items) {
    BoundedQueue<int> queue(3, WhenFull::drop_oldest);
    for (int i = 1; i <= 5; ++i) {
        // push is [[nodiscard]]; static_cast<void> says "ignored on purpose".
        static_cast<void>(queue.push(i));
    }
    LLD_CHECK_EQ(queue.stats().dropped, 2u);
    LLD_CHECK(queue.pop() == 3);
    LLD_CHECK(queue.pop() == 4);
    LLD_CHECK(queue.pop() == 5);
}

// A producer thread pushes 1, 2, 3 into room for two. Proves the third
// push waits until the main thread pops, and then finishes.
LLD_TEST(block_makes_the_producer_wait_until_there_is_room) {
    BoundedQueue<int> queue(2, WhenFull::block);
    // How many pushes have returned. Atomic, because the producer writes it
    // while the main thread reads it.
    std::atomic<int> pushed{0};
    std::jthread producer([&queue, &pushed] {
        for (int i = 1; i <= 3; ++i) {
            static_cast<void>(queue.push(i));
            pushed.store(i);
        }
    });
    // Waits until two pushes have returned. yield() lets other threads run
    // instead of spinning flat out.
    while (pushed.load() < 2) {
        std::this_thread::yield();
    }
    // Gives a wrongly non-blocking third push time to finish, so that the
    // check below would catch it. A correct queue passes whatever the timing.
    std::this_thread::sleep_for(20ms);
    LLD_CHECK_EQ(pushed.load(), 2);  // the third push cannot finish: the queue is full
    LLD_CHECK(queue.pop() == 1);
    // join() waits for the producer to end. Calling it here, rather than
    // leaving it to the jthread's destructor, lets the checks below run
    // after the producer is done.
    producer.join();  // the pop made room, so the third push finishes
    LLD_CHECK_EQ(pushed.load(), 3);
    LLD_CHECK_EQ(queue.stats().high_water, 2u);  // never more than two queued
}
// [/snippet:policy-tests]

// [snippet:close-tests]
// One thread only. Proves that after close() a push is refused, the items
// already queued still come out in order, and then pop() says "done".
LLD_TEST(close_lets_consumers_drain_then_tells_them_to_stop) {
    BoundedQueue<std::string> queue(4, WhenFull::block);
    static_cast<void>(queue.push("a"));
    static_cast<void>(queue.push("b"));
    queue.close();
    LLD_CHECK(queue.push("c") == PushResult::closed);
    LLD_CHECK(queue.pop() == "a");
    LLD_CHECK(queue.pop() == "b");
    LLD_CHECK(!queue.pop().has_value());  // std::nullopt: closed and empty
}

// Sets up a producer stuck on a full queue and a consumer stuck on an
// empty one. Proves close() wakes both, with "closed" and "no item".
LLD_TEST(close_wakes_a_blocked_producer_and_a_blocked_consumer) {
    BoundedQueue<int> full(1, WhenFull::block);
    BoundedQueue<int> empty(1, WhenFull::block);
    static_cast<void>(full.push(1));  // room for one, so `full` is now full
    PushResult producer_result = PushResult::accepted;  // read after the join
    bool consumer_got_item = true;                       // read after the join
    {
        // Each thread writes its own plain variable. The main thread reads
        // them only after the joins, which makes the writes visible.
        std::jthread producer([&] { producer_result = full.push(2); });  // waits: full
        std::jthread consumer([&] { consumer_got_item = empty.pop().has_value(); });  // waits
        std::this_thread::sleep_for(20ms);  // likely, not certain, that both are waiting
        full.close();
        empty.close();
    }  // both threads have returned, so both are joined here
    LLD_CHECK(producer_result == PushResult::closed);
    LLD_CHECK(!consumer_got_item);
}
// A producer pushes one item and then throws. Proves the CloseOnExit guard
// closes the queue as the exception leaves the block, so the consumer gets
// the item, stops, and can be joined.
LLD_TEST(close_on_exit_closes_the_queue_when_a_producer_throws) {
    BoundedQueue<int> queue(2, WhenFull::block);
    int received = 0;  // read after the join
    try {
        std::jthread consumer([&] {
            while (queue.pop()) {
                ++received;
            }
        });
        const flow::CloseOnExit close_queue(queue);  // destroyed before consumer
        static_cast<void>(queue.push(1));
        throw std::runtime_error("producer failed");
        // Leaving the try block by this throw destroys its locals in
        // reverse order: close_queue first (the queue closes), then
        // consumer (which finishes its loop and is joined).
    } catch (const std::runtime_error&) {
    }  // without the guard, the consumer's join as the throw left `try` would hang
    LLD_CHECK_EQ(received, 1);
}
// [/snippet:close-tests]

// [snippet:concurrent-tests]
LLD_TEST(many_producers_and_consumers_lose_nothing_and_keep_each_producers_order) {
    constexpr int producers = 4;
    constexpr int per_producer = 2000;
    BoundedQueue<int> queue(8, WhenFull::block);
    // One vector per consumer, so no two threads ever write the same
    // vector. `received` itself is not resized while the threads run.
    std::vector<std::vector<int>> received(3);  // one vector per consumer
    {
        std::vector<std::jthread> consumers;
        for (std::size_t c = 0; c < received.size(); ++c) {
            // &mine = received[c] is an init-capture: inside the lambda,
            // `mine` is a reference to this consumer's own vector.
            consumers.emplace_back([&queue, &mine = received[c]] {
                while (const auto item = queue.pop()) {
                    mine.push_back(*item);
                }
            });
        }
        {
            std::vector<std::jthread> senders;
            for (int p = 0; p < producers; ++p) {
                senders.emplace_back([&queue, p] {
                    for (int i = 0; i < per_producer; ++i) {
                        // Each producer sends its own block of 2000 numbers,
                        // in increasing order (producer 0: 0 to 1999,
                        // producer 1: 2000 to 3999, ...). So every item is
                        // unique, and item / 2000 says which producer sent it.
                        static_cast<void>(queue.push(p * per_producer + i));
                    }
                });
            }
        }  // every producer has finished
        // Only now, with nothing left to send, is the queue closed.
        queue.close();
    }  // every consumer has drained the queue and stopped

    std::vector<int> all;
    bool each_producer_in_order = true;
    for (const auto& mine : received) {
        all.insert(all.end(), mine.begin(), mine.end());  // gather every item
        // For this consumer: the last item it saw from each producer.
        // Each producer's items must keep increasing.
        std::vector<int> last(producers, -1);
        for (const int item : mine) {
            const int p = item / per_producer;
            each_producer_in_order = each_producer_in_order && item > last[p];
            last[p] = item;
        }
    }
    std::sort(all.begin(), all.end());
    // 0, 1, 2, ..., 7999: what `all` must be once sorted.
    std::vector<int> expected(producers * per_producer);
    for (std::size_t i = 0; i < expected.size(); ++i) {
        expected[i] = static_cast<int>(i);
    }
    LLD_CHECK(all == expected);  // every item exactly once: none lost, none twice
    LLD_CHECK(each_producer_in_order);
    LLD_CHECK(queue.stats().high_water <= 8u);
}
// [/snippet:concurrent-tests]

LLD_TEST(a_queue_with_no_room_is_refused) {
    LLD_CHECK_THROWS(BoundedQueue<int>(0, WhenFull::block), std::invalid_argument);
}

// [snippet:slots-tests]
// 8 threads each take a slot 200 times from 3 slots. Checks that no thread
// ever found more than 3 holders inside at once.
LLD_TEST(slots_never_let_more_than_their_count_in) {
    flow::Slots slots(3);
    std::atomic<int> inside{0};
    std::atomic<int> too_many{0};
    {
        std::vector<std::jthread> users;
        for (int t = 0; t < 8; ++t) {
            users.emplace_back([&] {
                for (int i = 0; i < 200; ++i) {
                    // The permit lives until the end of this loop pass.
                    const flow::Slots::Permit permit = slots.acquire();
                    // fetch_add returns the old count; + 1 includes this thread.
                    if (inside.fetch_add(1) + 1 > 3) {
                        too_many.fetch_add(1);
                    }
                    std::this_thread::yield();
                    inside.fetch_sub(1);  // leaves before the permit is released
                }
            });
        }
    }
    LLD_CHECK_EQ(too_many.load(), 0);
}

// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// an exception of that type.
LLD_TEST(slots_refuse_a_count_below_one) {
    LLD_CHECK_THROWS(flow::Slots(0), std::invalid_argument);
}

// Takes the only slot, then throws inside the permit's scope. Proves the
// slot is free again once the exception has left that scope.
LLD_TEST(a_permit_is_returned_when_an_exception_leaves_its_scope) {
    flow::Slots slots(1);
    try {
        const flow::Slots::Permit permit = slots.acquire();
        throw std::runtime_error("export failed");
    } catch (const std::runtime_error&) {
    }  // the throw destroyed `permit` on its way here, releasing the slot
    // try_acquire never waits. (The standard lets it fail now and then even
    // when a slot is free, so this check could in principle fail falsely.)
    auto again = slots.try_acquire();
    LLD_CHECK(again.has_value());
    LLD_CHECK(!slots.try_acquire().has_value());  // the only slot is taken by `again`
}
// [/snippet:slots-tests]
