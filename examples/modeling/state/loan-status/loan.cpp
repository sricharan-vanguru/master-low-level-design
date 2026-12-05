// MOD-10 example: one switch per event. No switch has a `default:`, so the
// compiler warns (-Wswitch, part of -Wall) if a status is added to the enum
// and some event does not handle it.
#include "loan.hpp"

#include <algorithm>

namespace lld::modeling::state {

std::string_view to_string(LoanStatus status) noexcept {
    switch (status) {
        case LoanStatus::on_loan: return "on loan";
        case LoanStatus::overdue: return "overdue";
        case LoanStatus::lost: return "lost";
        case LoanStatus::returned: return "returned";
    }
    return "unknown";  // not reached: every enumerator is handled above
}

// [snippet:renew]
// The "renew" column of the state table. The switch jumps to the case for
// the current state. Several case labels in a row share the code after the
// last of them, so overdue, lost, and returned all reach `return false`.
bool Loan::renew() {
    switch (status_) {
        case LoanStatus::on_loan:
            // Already renewed twice: refuse before changing anything.
            if (renewals_ == max_renewals) return false;  // guard
            ++renewals_;                                  // action
            due_day_ += renewal_days;
            return true;  // stays on loan
            // Each case ends in `return`, so control never "falls through"
            // from one state's code into the next.
        case LoanStatus::overdue:
        case LoanStatus::lost:
        case LoanStatus::returned:
            return false;  // no transition
    }
    return false;  // not reached: kept for a value outside the enum
}
// [/snippet:renew]

// [snippet:events]
// The other three events, written the same way: one switch over the state,
// one case per row of the table, and `return false` for every refusal.

// Sent at the end of each day. Only a loan that is on loan and past its due
// day changes; any other loan ignores the event.
bool Loan::end_of_day(int today) {
    switch (status_) {
        case LoanStatus::on_loan:
            // `<=`: at the end of the due day itself, the loan is not late.
            if (today <= due_day_) return false;  // guard: not late yet
            status_ = LoanStatus::overdue;
            return true;
        case LoanStatus::overdue:
        case LoanStatus::lost:
        case LoanStatus::returned:
            return false;
    }
    return false;
}

// A lost report is accepted from on loan or overdue (no guard). A loan that
// is already lost, or has been returned, refuses it.
bool Loan::report_lost() {
    switch (status_) {
        case LoanStatus::on_loan:
        case LoanStatus::overdue:
            status_ = LoanStatus::lost;
            return true;
        case LoanStatus::lost:
        case LoanStatus::returned:
            return false;
    }
    return false;
}

// Accepted from every state except returned, including lost: a lost book
// may turn up after all. Returned is final, so a second give_back refuses.
bool Loan::give_back(int today) {
    switch (status_) {
        case LoanStatus::on_loan:
        case LoanStatus::overdue:
        case LoanStatus::lost:
            // The fine depends on the dates, not on the state: a loan that is
            // late but was never marked overdue is fined the same.
            // Days late is today - due_day_; std::max(0, ...) turns an early
            // return (a negative number) into 0 days. Returned on day 53,
            // due day 48: 5 days * 20 cents = 100 cents.
            fine_cents_ = std::max(0, today - due_day_) * fine_per_day_cents;
            status_ = LoanStatus::returned;
            return true;
        case LoanStatus::returned:
            return false;
    }
    return false;
}
// [/snippet:events]

}  // namespace lld::modeling::state
