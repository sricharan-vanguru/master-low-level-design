#include "doubles.hpp"
#include "reminders.hpp"

#include <lld_test.hpp>

#include <chrono>
#include <vector>

using namespace std::chrono_literals;
using clinic::deliver_with_retry;
using clinic::SendResult;
using clinic::testing::SpyNotifier;

// [snippet:retry-tests]
// deliver_with_retry takes its sleeper as a template parameter, so these
// tests pass a lambda directly. Nothing waits, and the wait is not a
// virtual call.
// Busy twice, then (script used up) sent, with 5 attempts allowed: proves the loop stops at
// the first success, after 3 sends, and waited 100 ms then 200 ms in between.
LLD_TEST(a_busy_network_is_retried_until_the_message_goes) {
    SpyNotifier notifier({SendResult::unavailable, SendResult::unavailable});
    std::vector<std::chrono::milliseconds> waits;
    // A lambda: a small unnamed function. `[&waits]` captures the vector by reference, so
    // each call appends to this test's `waits`, which outlives the lambda.
    const auto record = [&waits](std::chrono::milliseconds wait) { waits.push_back(wait); };

    LLD_CHECK(deliver_with_retry(notifier, "+15550100", "hi", 5, record) == SendResult::sent);

    LLD_CHECK_EQ(notifier.calls.size(), 3u);  // busy, busy, sent
    const std::vector<std::chrono::milliseconds> expected{100ms, 200ms};
    LLD_CHECK(waits == expected);
}

// Busy for all 4 attempts allowed: proves it gives up with "unavailable" after exactly 4
// sends, and waits only between them (3 times), not after the last one.
LLD_TEST(retrying_stops_after_the_last_attempt_without_a_final_wait) {
    SpyNotifier notifier({SendResult::unavailable, SendResult::unavailable,
                          SendResult::unavailable, SendResult::unavailable});
    int wait_count = 0;

    // `[&]` captures what the lambda uses (wait_count) by reference. The duration parameter
    // has no name: this test counts the waits and ignores their length.
    const SendResult result = deliver_with_retry(notifier, "+15550100", "hi", 4,
                                                 [&](std::chrono::milliseconds) { ++wait_count; });

    LLD_CHECK(result == SendResult::unavailable);
    LLD_CHECK_EQ(notifier.calls.size(), 4u);
    LLD_CHECK_EQ(wait_count, 3);
}

// Rejected at once: proves there is no second send and no wait, though 5 attempts are allowed.
LLD_TEST(a_rejected_number_is_not_retried) {
    SpyNotifier notifier({SendResult::rejected});
    int wait_count = 0;

    const SendResult result = deliver_with_retry(notifier, "555-0102", "hi", 5,
                                                 [&](std::chrono::milliseconds) { ++wait_count; });

    LLD_CHECK(result == SendResult::rejected);
    LLD_CHECK_EQ(notifier.calls.size(), 1u);
    LLD_CHECK_EQ(wait_count, 0);
}
// [/snippet:retry-tests]
