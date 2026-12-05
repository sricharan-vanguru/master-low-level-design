#include "fake_provider.hpp"
#include "payments.hpp"
#include "recent_ids.hpp"
#include "retry.hpp"

#include <lld_test.hpp>

#include <chrono>
#include <stdexcept>
#include <vector>

using namespace std::chrono_literals;
using pay::ChargeRequest;
using pay::FakeProvider;
using pay::Outcome;
using pay::RetryingCharger;
using pay::RetryPolicy;
using Fault = FakeProvider::Fault;

namespace {

// [snippet:fakes]
// Records each wait instead of sleeping, so the tests are fast and can
// check the delays exactly. `waits` is public on purpose: a test reads it
// afterwards to see every delay the charger asked for, in order.
class RecordingSleeper final : public pay::Sleeper {
public:
    void sleep_for(std::chrono::milliseconds delay) override { waits.push_back(delay); }
    std::vector<std::chrono::milliseconds> waits;
};

// Jitter fixed at one half, so every delay is half its backoff limit.
// A plain function can be passed where the charger wants a
// std::function<double()>: it takes nothing and returns a double.
double half() { return 0.5; }
// [/snippet:fakes]

}  // namespace

// [snippet:backoff-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) does the same
// for actual == expected and also prints both values when they differ;
// LLD_CHECK_THROWS(expr, type) fails unless the expression throws that
// type. They come from the site's small test header, lld_test.hpp.
// 100ms and 1000ms are chrono literals, made available by
// `using namespace std::chrono_literals` at the top of the file.

// The pure function on its own: limits 100, 200, 400, 800, then the cap.
// Retry 5 would be 1600 without the cap; retry 60 checks that the loop
// stops at the cap instead of doubling on.
LLD_TEST(backoff_doubles_and_stops_at_the_cap) {
    const RetryPolicy policy{10, 100ms, 1000ms};
    LLD_CHECK(pay::backoff_limit(policy, 1) == 100ms);
    LLD_CHECK(pay::backoff_limit(policy, 2) == 200ms);
    LLD_CHECK(pay::backoff_limit(policy, 3) == 400ms);
    LLD_CHECK(pay::backoff_limit(policy, 4) == 800ms);
    LLD_CHECK(pay::backoff_limit(policy, 5) == 1000ms);
    LLD_CHECK(pay::backoff_limit(policy, 60) == 1000ms);
}

// The largest possible cap. Plain doubling from 1 ms would overflow the
// count (a signed 64-bit number with GCC and Clang) on its 63rd doubling,
// long before retry 100; the "more than half
// the cap? then jump to the cap" rule reaches the cap without that. The
// constructor would refuse this policy (over a day), but the free function
// accepts it, which is what this test exercises.
LLD_TEST(backoff_reaches_a_huge_cap_without_overflowing) {
    const RetryPolicy policy{100, 1ms, std::chrono::milliseconds::max()};
    LLD_CHECK(pay::backoff_limit(policy, 100) == std::chrono::milliseconds::max());
}

// Three "unavailable" faults, then success on attempt 4. After attempts 1,
// 2, and 3 the limits are 100, 200, and 400 ms, and half of each is waited.
LLD_TEST(the_charger_waits_a_jittered_fraction_of_each_limit) {
    FakeProvider provider(1'000'00);  // declines only above 1000.00
    RecordingSleeper sleeper;
    RetryingCharger charger(provider, RetryPolicy{4, 100ms, 1000ms}, sleeper, half);
    provider.script({Fault::unavailable, Fault::unavailable, Fault::unavailable});
    static_cast<void>(charger.charge({"k1", "acct", 10'00}));
    // The extra parentheses matter: without them the preprocessor would
    // split the macro's argument at the commas inside the braces.
    // std::vector{...} works out the element type from the values.
    LLD_CHECK(sleeper.waits == (std::vector{50ms, 100ms, 200ms}));
}
// [/snippet:backoff-tests]

// [snippet:retry-tests]
// Two lost replies with the default policy (4 attempts). Attempt 1 charges
// and records the key; attempt 2 is a repeat whose reply is lost too;
// attempt 3 gets the stored receipt. Three calls, one charge.
LLD_TEST(a_lost_reply_is_retried_with_the_same_key_and_charges_once) {
    FakeProvider provider(1'000'00);
    RecordingSleeper sleeper;
    RetryingCharger charger(provider, RetryPolicy{}, sleeper, half);
    provider.script({Fault::lose_response, Fault::lose_response});
    const pay::Receipt receipt = charger.charge({"order-1", "acct", 10'00});
    LLD_CHECK(receipt.outcome == Outcome::charged);
    LLD_CHECK_EQ(provider.calls(), 3);
    LLD_CHECK_EQ(provider.charges_to("acct"), 1);
}

// 10.00 against a 5.00 limit: declined on the first call, and that answer
// comes back as a Receipt, so there is no retry and no wait.
LLD_TEST(a_decline_is_not_retried) {
    FakeProvider provider(5'00);
    RecordingSleeper sleeper;
    RetryingCharger charger(provider, RetryPolicy{}, sleeper, half);
    LLD_CHECK(charger.charge({"order-1", "acct", 10'00}).outcome == Outcome::declined);
    LLD_CHECK_EQ(provider.calls(), 1);
    LLD_CHECK(sleeper.waits.empty());
}

// Three attempts allowed, three replies lost: the third failure is
// rethrown. Waits come only between attempts, so there are two. A later
// call (the script is now empty) finds the record from attempt 1.
LLD_TEST(after_the_last_attempt_the_failure_reaches_the_caller) {
    FakeProvider provider(1'000'00);
    RecordingSleeper sleeper;
    RetryingCharger charger(provider, RetryPolicy{3, 10ms, 100ms}, sleeper, half);
    provider.script({Fault::lose_response, Fault::lose_response, Fault::lose_response});
    LLD_CHECK_THROWS(charger.charge({"order-1", "acct", 10'00}), pay::TransientFailure);
    LLD_CHECK_EQ(provider.calls(), 3);
    // 2u is an unsigned 2, to match the unsigned type size() returns.
    LLD_CHECK_EQ(sleeper.waits.size(), 2u);  // no wait after the last attempt
    // The first attempt did charge; asking again finds that answer.
    LLD_CHECK(charger.charge({"order-1", "acct", 10'00}).outcome == Outcome::charged);
    LLD_CHECK_EQ(provider.charges_to("acct"), 1);
}

// The same key with a different amount: one call for the first charge,
// one for the refused request. A retry would have made it three.
LLD_TEST(a_reused_key_is_refused_and_not_retried) {
    FakeProvider provider(1'000'00);
    RecordingSleeper sleeper;
    RetryingCharger charger(provider, RetryPolicy{}, sleeper, half);
    static_cast<void>(charger.charge({"order-1", "acct", 10'00}));
    LLD_CHECK_THROWS(charger.charge({"order-1", "acct", 20'00}), pay::KeyReused);
    LLD_CHECK_EQ(provider.calls(), 2);
}

// An empty key is refused before the gateway is called at all.
LLD_TEST(the_charger_refuses_a_request_without_a_key) {
    FakeProvider provider(1'000'00);
    RecordingSleeper sleeper;
    RetryingCharger charger(provider, RetryPolicy{}, sleeper, half);
    LLD_CHECK_THROWS(charger.charge({"", "acct", 10'00}), std::invalid_argument);
    LLD_CHECK_EQ(provider.calls(), 0);
}

// Each line builds a temporary charger whose constructor throws: no
// attempts, a cap below the first delay, and a cap over a day (25h is a
// chrono literal for 25 hours, converted to milliseconds).
LLD_TEST(a_policy_without_attempts_is_refused) {
    FakeProvider provider(1'000'00);
    RecordingSleeper sleeper;
    LLD_CHECK_THROWS(RetryingCharger(provider, RetryPolicy{0, 10ms, 100ms}, sleeper, half),
                     std::invalid_argument);
    LLD_CHECK_THROWS(RetryingCharger(provider, RetryPolicy{3, 100ms, 10ms}, sleeper, half),
                     std::invalid_argument);
    LLD_CHECK_THROWS(RetryingCharger(provider, RetryPolicy{3, 100ms, 25h}, sleeper, half),
                     std::invalid_argument);
}
// [/snippet:retry-tests]

// [snippet:provider-tests]
// The stub's own two rules, without the charger. Same keyed request twice:
// the second receipt is the stored one (same charge id), and one charge.
LLD_TEST(the_provider_answers_a_repeated_key_from_its_record) {
    FakeProvider provider(1'000'00);
    const ChargeRequest request{"order-1", "acct", 10'00};
    const pay::Receipt first = provider.charge(request);
    const pay::Receipt again = provider.charge(request);
    LLD_CHECK(first == again);
    LLD_CHECK_EQ(provider.charges_to("acct"), 1);
}

// No key, so no record: the same request twice is two charges.
LLD_TEST(without_a_key_every_call_is_a_new_charge) {
    FakeProvider provider(1'000'00);
    const ChargeRequest request{"", "acct", 10'00};
    static_cast<void>(provider.charge(request));
    static_cast<void>(provider.charge(request));
    LLD_CHECK_EQ(provider.charges_to("acct"), 2);
}
// [/snippet:provider-tests]

// [snippet:dedup-tests]
// Room for 10, so nothing is forgotten: the second "a" is a repeat.
LLD_TEST(recent_ids_recognize_a_repeat) {
    pay::RecentIds seen(10);
    LLD_CHECK(seen.first_time("a"));
    LLD_CHECK(seen.first_time("b"));
    LLD_CHECK(!seen.first_time("a"));
}

// Room for 2. After "c" the window holds "b" and "c"; "c" again is a
// repeat; "a" is taken as new, the known limit of a bounded window.
// Adding "a" then pushes out "b", leaving "c" and "a".
LLD_TEST(recent_ids_forget_the_oldest_beyond_their_capacity) {
    pay::RecentIds seen(2);
    LLD_CHECK(seen.first_time("a"));
    LLD_CHECK(seen.first_time("b"));
    LLD_CHECK(seen.first_time("c"));  // "a" is forgotten
    LLD_CHECK(!seen.first_time("c"));
    LLD_CHECK(seen.first_time("a"));  // a repeat that came too late
}
// [/snippet:dedup-tests]

LLD_TEST(recent_ids_need_room) {
    LLD_CHECK_THROWS(pay::RecentIds(0), std::invalid_argument);
}
