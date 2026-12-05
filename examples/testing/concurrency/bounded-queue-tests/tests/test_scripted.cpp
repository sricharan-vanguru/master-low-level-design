// Deterministic tests of the queue's waiting, in one thread. Each script
// plays out one interleaving of the other threads, the same way on every
// run.

#include "bounded_queue.hpp"
#include "scripted_cond_var.hpp"

#include <lld_test.hpp>

using shipping::BoundedQueue;
using shipping::testing::BlockedForever;
using shipping::testing::Script;
using shipping::testing::ScriptedCondVar;

using TestQueue = BoundedQueue<int, ScriptedCondVar>;

// [snippet:blocking-tests]
// TestQueue is BoundedQueue<int, ScriptedCondVar>: a queue of int whose
// waits run the script instead of blocking. LLD_TEST(name) defines a test;
// LLD_CHECK(condition) records a failure if the condition is false;
// LLD_CHECK_EQ(actual, expected) compares with == and prints both values on
// a failure; LLD_CHECK_THROWS(expression, type) fails unless the expression
// throws that type. They come from the site's test header, lld_test.hpp.
//
// An empty queue makes pop() wait, and with no steps, nothing can wake it.
LLD_TEST(a_consumer_waits_while_the_queue_is_empty) {
    Script script;  // nothing else happens
    // Room for 2 items. `script` is passed on to both condition variables.
    TestQueue queue(2, script);
    LLD_CHECK_THROWS(queue.pop(), BlockedForever);
    // 0u is 0 as an unsigned number, the same kind as the size_t count.
    LLD_CHECK_EQ(queue.stats().waiting_consumers, 0u);  // no longer counted once it gave up
}

LLD_TEST(a_consumer_wakes_when_an_item_is_pushed) {
    Script script;
    TestQueue queue(2, script);
    // The step is written now and runs later, inside pop()'s wait, while
    // the lock is released. [&] lets it use `queue` by reference.
    script.then([&] { LLD_CHECK(queue.push(1)); });
    // pop() returns std::optional<int>; comparing it with 1 is true only
    // if it holds 1.
    LLD_CHECK(queue.pop() == 1);
    LLD_CHECK(script.finished());
}

LLD_TEST(a_producer_waits_while_the_queue_is_full_until_an_item_is_taken) {
    Script script;
    // Room for one item, so the first push fills it.
    TestQueue queue(1, script);
    LLD_CHECK(queue.push(1));
    script.then([&] { LLD_CHECK(queue.pop() == 1); });
    // Full, so push(2) waits; the step takes 1, which makes room and
    // notifies not_full_, and push(2) then queues its item.
    LLD_CHECK(queue.push(2));
    // Full again, with no steps left: the wait cannot end. push is
    // [[nodiscard]], hence the cast to void.
    LLD_CHECK_THROWS(static_cast<void>(queue.push(3)), BlockedForever);  // nobody pops again
    // push(3) left by the exception, so 3 was never queued; 2 is still the only item.
    LLD_CHECK(queue.pop() == 2);
}
// [/snippet:blocking-tests]

// [snippet:interleaving-tests]
// Between the notify and the moment the woken consumer has the lock
// again, another consumer that was not waiting takes the item.
LLD_TEST(a_consumer_that_loses_the_item_to_another_waits_again) {
    Script script;
    TestQueue queue(2, script);
    script.then([&] {
        LLD_CHECK(queue.push(1));     // a producer pushes, and notifies
        LLD_CHECK(queue.pop() == 1);  // another consumer takes it first
    });
    // Only reached if pop() waits again after losing the 1.
    script.then([&] { LLD_CHECK(queue.push(2)); });
    LLD_CHECK(queue.pop() == 2);
}

LLD_TEST(a_spurious_wakeup_is_not_taken_for_an_item) {
    Script script;
    TestQueue queue(2, script);
    // pop() is woken first with the queue still empty, and must wait again.
    script.then_spurious_wakeup();
    script.then([&] { LLD_CHECK(queue.push(3)); });
    LLD_CHECK(queue.pop() == 3);
}

LLD_TEST(close_wakes_a_waiting_consumer_with_nothing) {
    Script script;
    TestQueue queue(2, script);
    // close() notifies both condition variables, so the waiting pop()
    // wakes to a closed, empty queue and returns std::nullopt.
    script.then([&] { queue.close(); });
    LLD_CHECK(!queue.pop().has_value());
}

LLD_TEST(close_wakes_a_waiting_producer_and_refuses_its_item) {
    Script script;
    TestQueue queue(1, script);
    LLD_CHECK(queue.push(1));
    script.then([&] { queue.close(); });
    // push(2) waits on the full queue, is woken by close(), and returns
    // false: its item is dropped.
    LLD_CHECK(!queue.push(2));
    LLD_CHECK(queue.pop() == 1);  // what was queued before close can still be taken
    LLD_CHECK(!queue.pop().has_value());
}
// [/snippet:interleaving-tests]

LLD_TEST(a_queue_with_no_room_is_refused) {
    Script script;
    LLD_CHECK_THROWS(TestQueue(0, script), std::invalid_argument);
}
