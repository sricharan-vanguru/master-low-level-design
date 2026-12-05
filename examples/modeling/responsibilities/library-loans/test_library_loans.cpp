// MOD-01 tests: each object keeps its own responsibility, and the desk
// combines them correctly.
#include "catalog.hpp"
#include "loan_desk.hpp"
#include "loan_ledger.hpp"
#include "member_account.hpp"

#include <lld_test.hpp>

#include <stdexcept>
#include <string>

using namespace lld::modeling;

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure if
// the condition is false. LLD_CHECK_EQ(actual, expected) records a failure
// unless the two are equal, and prints both. LLD_CHECK_THROWS(expression,
// type) fails unless the expression throws that type of exception. They come
// from the site's small test header, lld_test.hpp.

// The account alone, no desk: with a limit of 2, holding 2 is allowed and
// 3 is not; blocking refuses even 1; unblocking allows it again.
LLD_TEST(account_decides_its_own_limit_and_standing) {
    MemberAccount account("M-1", 2);
    LLD_CHECK(account.may_hold(2));
    LLD_CHECK(!account.may_hold(3));
    account.block();
    LLD_CHECK(!account.may_hold(1));
    account.unblock();
    LLD_CHECK(account.may_hold(1));
}

// The ledger alone: two loans for M-1 open; a second loan of C-2 (to M-2)
// is refused because C-2 is already out. close() hands back the loan it
// removed, and closing the same copy again gives an empty optional.
LLD_TEST(ledger_counts_loans_per_member) {
    LoanLedger ledger;
    LLD_CHECK(ledger.open({"C-1", "M-1", 10}));
    LLD_CHECK(ledger.open({"C-2", "M-1", 10}));
    LLD_CHECK(!ledger.open({"C-2", "M-2", 10}));  // already on loan
    LLD_CHECK_EQ(ledger.count_for("M-1"), 2);
    LLD_CHECK_EQ(ledger.count_for("M-2"), 0);
    const auto closed = ledger.close("C-1");
    // `closed->member_id` reads a field of the Loan inside the optional;
    // has_value() is checked first, and && stops early if it is false.
    LLD_CHECK(closed.has_value() && closed->member_id == "M-1");
    LLD_CHECK(!ledger.close("C-1").has_value());
}

// A successful checkout changes both collaborators: the catalog shows the
// copy as out, the ledger has one loan for the member, and that loan is due
// on day 100 + 21 = 121.
LLD_TEST(desk_sets_the_due_day_and_updates_both_collaborators) {
    Catalog catalog;
    catalog.add("C-1", "Dune");
    LoanLedger ledger;
    LoanDesk desk(catalog, ledger, 21);
    const MemberAccount member("M-1", 5);

    LLD_CHECK(desk.check_out(member, "C-1", 100) == CheckoutResult::lent);
    LLD_CHECK(!catalog.is_on_shelf("C-1"));
    LLD_CHECK_EQ(ledger.count_for("M-1"), 1);
    const auto loan = ledger.close("C-1");
    LLD_CHECK(loan.has_value() && loan->due_day == 121);
}

// Refusals change nothing. The member is blocked, so an unknown copy is
// refused as no_such_copy (that check comes first), and a real copy as
// member_may_not_borrow. Afterwards C-1 is still on the shelf, M-1 has no
// loans, and check_in reports that C-1 was never out.
LLD_TEST(desk_refusals_change_nothing) {
    Catalog catalog;
    catalog.add("C-1", "Dune");
    LoanLedger ledger;
    LoanDesk desk(catalog, ledger, 21);
    MemberAccount member("M-1", 1);
    member.block();

    LLD_CHECK(desk.check_out(member, "C-9", 100) == CheckoutResult::no_such_copy);
    LLD_CHECK(desk.check_out(member, "C-1", 100) == CheckoutResult::member_may_not_borrow);
    LLD_CHECK(catalog.is_on_shelf("C-1"));
    LLD_CHECK_EQ(ledger.count_for("M-1"), 0);
    LLD_CHECK(!desk.check_in("C-1"));  // was never lent
}

// The shelf check: once C-1 is lent to M-1, M-2 is refused, and the ledger
// still shows the one loan with M-1 and none with M-2.
LLD_TEST(desk_refuses_a_copy_that_is_out) {
    Catalog catalog;
    catalog.add("C-1", "Dune");
    LoanLedger ledger;
    LoanDesk desk(catalog, ledger, 21);
    const MemberAccount first("M-1", 1);
    const MemberAccount second("M-2", 1);

    LLD_CHECK(desk.check_out(first, "C-1", 100) == CheckoutResult::lent);
    LLD_CHECK(desk.check_out(second, "C-1", 101) == CheckoutResult::not_on_shelf);
    LLD_CHECK_EQ(ledger.count_for("M-1"), 1);
    LLD_CHECK_EQ(ledger.count_for("M-2"), 0);
}

// The catalog alone: an ID can be added once; an unknown copy is not on
// the shelf; and mark_lent on an unknown copy throws, as its comment says.
LLD_TEST(catalog_rejects_unknown_copies) {
    Catalog catalog;
    LLD_CHECK(catalog.add("C-1", "Dune"));
    LLD_CHECK(!catalog.add("C-1", "Emma"));
    LLD_CHECK(!catalog.is_on_shelf("C-9"));
    LLD_CHECK_THROWS(catalog.mark_lent("C-9"), std::out_of_range);
}
// [/snippet:tests]
