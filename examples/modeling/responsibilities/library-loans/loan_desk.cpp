// MOD-01 example: loan desk implementation.
//
// Ownership and thread safety: see loan_desk.hpp.
#include "loan_desk.hpp"

namespace lld::modeling {

// [snippet:desk-impl]
// Asks first, changes last. The three checks only read; each one that fails
// returns its reason at once, so later lines run only if every earlier
// check passed, and a refused checkout changes nothing.
CheckoutResult LoanDesk::check_out(const MemberAccount& member, const std::string& copy_id,
                                   int today) {
    if (!catalog_.owns(copy_id)) return CheckoutResult::no_such_copy;
    if (!catalog_.is_on_shelf(copy_id)) return CheckoutResult::not_on_shelf;
    // The ledger knows how many loans the member has now; "+ 1" counts the
    // copy being borrowed, and the account decides if that many is allowed.
    if (!member.may_hold(ledger_.count_for(member.id()) + 1)) {
        return CheckoutResult::member_may_not_borrow;
    }
    // A copy is on the shelf exactly when it has no open loan, so open()
    // succeeds here. If it throws (out of memory), nothing has changed yet.
    // {copy_id, member.id(), today + loan_days_} builds a Loan in field
    // order; the due day is today plus the loan period.
    ledger_.open({copy_id, member.id(), today + loan_days_});
    // Cannot throw: owns(copy_id) was checked above.
    catalog_.mark_lent(copy_id);
    return CheckoutResult::lent;
}

// The ledger decides whether the copy was out. close() returns an empty
// optional if it was not, and `!` on an empty optional is true, so the
// function returns false and changes nothing. The closed Loan itself is not
// needed here, so the returned optional is destroyed straight away.
bool LoanDesk::check_in(const std::string& copy_id) {
    if (!ledger_.close(copy_id)) return false;
    catalog_.mark_returned(copy_id);
    return true;
}
// [/snippet:desk-impl]

}  // namespace lld::modeling
