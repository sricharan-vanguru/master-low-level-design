// MOD-01 example: the loan desk coordinates a checkout or return. It
// decides nothing that another object already knows; it asks them.
//
// Ownership: LoanDesk does not own the catalog or the ledger. It holds
// references to them, so both must outlive it (main creates all three).
// Thread safety: none; use from one thread.
#pragma once

#include "catalog.hpp"
#include "loan_ledger.hpp"
#include "member_account.hpp"

#include <string>

namespace lld::modeling {

// [snippet:desk]
// Every way a checkout can end: lent, or refused for one named reason.
// Refusals are ordinary outcomes (a member asks for a copy that is out), so
// they are returned as values, not thrown as exceptions.
enum class CheckoutResult { lent, no_such_copy, not_on_shelf, member_may_not_borrow };

// Does: carries out checkouts and returns, by asking its collaborators.
// Knows: only the loan period, and who its collaborators are.
class LoanDesk {
public:
    // Binds the desk to the caller's catalog and ledger (no copies are made)
    // and remembers how many days a loan lasts.
    LoanDesk(Catalog& catalog, LoanLedger& ledger, int loan_days) noexcept
        : catalog_(catalog), ledger_(ledger), loan_days_(loan_days) {}

    // Lends copy_id to member on day `today`, due back loan_days later, or
    // says why not. A refusal changes nothing. The member is passed to each
    // call, not stored, because one desk serves many members.
    CheckoutResult check_out(const MemberAccount& member, const std::string& copy_id, int today);
    // Returns false if the copy was not on loan.
    // Otherwise closes the loan, puts the copy back on the shelf, and
    // returns true.
    bool check_in(const std::string& copy_id);

private:
    // References, not copies: the desk works on the very catalog and ledger
    // that main created. A reference cannot be null or re-pointed, and the
    // two objects must outlive the desk.
    Catalog& catalog_;
    LoanLedger& ledger_;
    int loan_days_;
};
// [/snippet:desk]

}  // namespace lld::modeling
