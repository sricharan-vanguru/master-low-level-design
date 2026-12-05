// CPP-16 example: library loan rules, written to be tested.
//
// Ownership: plain value types and pure functions.
// Thread safety: all functions are pure; safe from any thread.
#pragma once

#include <stdexcept>

namespace lld::testing {

// [snippet:rules]
// The numbers the rules depend on, gathered in one plain struct so a test
// (or a different library) can pass in its own. Each member has a default
// value, so `LoanPolicy policy;` or `LoanPolicy{}` gives the standard policy,
// and a test can change just the fields it cares about.
struct LoanPolicy {
    int loan_days = 21;          // length of one loan period
    int max_renewals = 2;        // renewals allowed per loan
    int fee_per_day_cents = 25;  // late fee per day; must be > 0
    int fee_cap_cents = 1'000;   // late fee never exceeds this
};

// Late fee for returning days_late days after the due date: 0 if on time or
// early, otherwise fee_per_day_cents per day, capped at fee_cap_cents.
[[nodiscard]] int late_fee_cents(const LoanPolicy& policy, int days_late);

// Whether a loan may be renewed. A loan with a hold from another member
// cannot be renewed. Throws std::invalid_argument if renewals_so_far < 0.
[[nodiscard]] bool can_renew(const LoanPolicy& policy, int renewals_so_far, bool has_hold);

// Days until the item is due when the loan has been renewed renewals times,
// counted from the day it was first borrowed: loan_days * (renewals + 1).
[[nodiscard]] int days_allowed(const LoanPolicy& policy, int renewals);
// [/snippet:rules]

}  // namespace lld::testing
