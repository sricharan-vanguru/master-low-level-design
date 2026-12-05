// CPP-16 example: loan rule implementations.
//
// Ownership and thread safety: see loan_rules.hpp.
#include "loan_rules.hpp"

#include <algorithm>

namespace lld::testing {

// [snippet:rules-impl]
// Three cases, in order: on time (no fee), so late the cap applies, and
// otherwise the daily fee times the days, still never above the cap. Like
// the other rules, it takes the policy by const reference: read, not copied.
int late_fee_cents(const LoanPolicy& policy, int days_late) {
    if (days_late <= 0) return 0;
    // Compare in days first, so a large days_late cannot overflow the
    // multiplication.
    // fee_cap_cents / fee_per_day_cents is the most days that still fit
    // under the cap (1000 / 25 = 40 with the defaults; integer division
    // rounds 120 / 50 down to 2). It divides by fee_per_day_cents, which is
    // why the policy requires that to be > 0. Beyond that many days, the fee
    // is the cap, and days_late is never multiplied.
    if (days_late > policy.fee_cap_cents / policy.fee_per_day_cents) {
        return policy.fee_cap_cents;
    }
    // Here days_late is at most cap / fee, so days_late * fee_per_day_cents
    // is at most the cap and fits in an int. std::min returns the smaller of
    // the two; after the check above it never changes the result, but it
    // states the rule "never above the cap" in the line that computes the fee.
    return std::min(days_late * policy.fee_per_day_cents, policy.fee_cap_cents);
}

// A negative count is a caller's bug, so it throws. Otherwise both
// conditions must hold: `!has_hold` (nobody else is waiting) and a renewal
// left. With max_renewals = 2, counts 0 and 1 may renew; 2 may not.
bool can_renew(const LoanPolicy& policy, int renewals_so_far, bool has_hold) {
    if (renewals_so_far < 0) throw std::invalid_argument("renewals cannot be negative");
    return !has_hold && renewals_so_far < policy.max_renewals;
}

// The first loan period, plus one more for each renewal: 21, 42, 63, ...
// It does not check `renewals`; can_renew decides whether a renewal is allowed.
int days_allowed(const LoanPolicy& policy, int renewals) {
    return policy.loan_days * (renewals + 1);
}
// [/snippet:rules-impl]

}  // namespace lld::testing
