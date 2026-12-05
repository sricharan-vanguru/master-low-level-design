// CPP-16 tests: arrange / act / assert, boundaries, and failure paths for
// the loan rules. The last group answers the page's exercise.
#include "loan_rules.hpp"

#include <lld_test.hpp>

#include <climits>
#include <stdexcept>

using lld::testing::can_renew;
using lld::testing::days_allowed;
using lld::testing::late_fee_cents;
using lld::testing::LoanPolicy;

// [snippet:aaa]
// LLD_TEST(name) { ... } defines one test and registers it, so the test
// program runs it. LLD_CHECK_EQ(actual, expected) records a failure, and
// prints both values, if they are not equal. Both come from lld_test.hpp.
LLD_TEST(late_fee_grows_by_the_day) {
    // Arrange: the inputs, including any policy the rule depends on.
    const LoanPolicy policy;  // defaults: 25 cents a day, capped at $10
    const int days_late = 3;

    // Act: exactly one call to the behaviour under test.
    const int fee = late_fee_cents(policy, days_late);

    // Assert: the observable result. 3 days * 25 cents = 75 cents.
    LLD_CHECK_EQ(fee, 75);
}
// [/snippet:aaa]

// [snippet:boundaries]
// Each edge of late_fee_cents with the default policy (25 a day, cap 1000,
// so the cap is reached on day 40), plus the largest int, which would
// overflow if it were multiplied by 25. INT_MAX comes from <climits>.
LLD_TEST(late_fee_boundaries) {
    const LoanPolicy policy;
    LLD_CHECK_EQ(late_fee_cents(policy, -1), 0);    // returned early
    LLD_CHECK_EQ(late_fee_cents(policy, 0), 0);     // returned on the due date
    LLD_CHECK_EQ(late_fee_cents(policy, 1), 25);    // first late day
    LLD_CHECK_EQ(late_fee_cents(policy, 39), 975);  // last day below the cap
    LLD_CHECK_EQ(late_fee_cents(policy, 40), 1000); // exactly at the cap
    LLD_CHECK_EQ(late_fee_cents(policy, 41), 1000); // past the cap
    LLD_CHECK_EQ(late_fee_cents(policy, INT_MAX), 1000);  // no overflow
}

// LLD_CHECK(condition) records a failure if the condition is false; with
// `!` in front, it checks that the answer is "no".
LLD_TEST(renewal_limit_boundaries) {
    const LoanPolicy policy;  // max_renewals = 2
    LLD_CHECK(can_renew(policy, 0, false));
    LLD_CHECK(can_renew(policy, 1, false));   // last allowed renewal
    LLD_CHECK(!can_renew(policy, 2, false));  // limit reached
}
// [/snippet:boundaries]

// [snippet:failure-paths]
// LoanPolicy{} creates a default policy on the spot, for this call only.
// Even with no renewals used, a hold means "no".
LLD_TEST(a_hold_blocks_renewal) {
    LLD_CHECK(!can_renew(LoanPolicy{}, 0, true));
}

// LLD_CHECK_THROWS(expression, type) fails unless the expression throws an
// exception of that type: the header's promise for a negative count.
LLD_TEST(negative_renewals_are_rejected) {
    LLD_CHECK_THROWS(can_renew(LoanPolicy{}, -1, false), std::invalid_argument);
}

// A policy with no renewals, 50 cents a day, and a 120-cent cap. 120 / 50
// is 2, so day 2 costs 2 * 50 = 100 and day 3 is past the limit: the cap.
LLD_TEST(rules_follow_a_custom_policy) {
    LoanPolicy strict;
    strict.max_renewals = 0;
    strict.fee_per_day_cents = 50;
    strict.fee_cap_cents = 120;
    LLD_CHECK(!can_renew(strict, 0, false));
    LLD_CHECK_EQ(late_fee_cents(strict, 2), 100);
    LLD_CHECK_EQ(late_fee_cents(strict, 3), 120);  // cap is not a multiple of the daily fee
}
// [/snippet:failure-paths]

// [snippet:exercise-answer]
// days_allowed is loan_days * (renewals + 1): 21 * 1, 21 * 2, 21 * 3 with
// the default policy, and 1 * 1 for a one-day policy.
LLD_TEST(days_allowed_boundaries) {
    const LoanPolicy policy;  // 21-day loans
    LLD_CHECK_EQ(days_allowed(policy, 0), 21);  // never renewed
    LLD_CHECK_EQ(days_allowed(policy, 1), 42);
    LLD_CHECK_EQ(days_allowed(policy, 2), 63);  // at the renewal limit
    LoanPolicy one_day;
    one_day.loan_days = 1;
    LLD_CHECK_EQ(days_allowed(one_day, 0), 1);  // smallest loan period
}
// [/snippet:exercise-answer]
