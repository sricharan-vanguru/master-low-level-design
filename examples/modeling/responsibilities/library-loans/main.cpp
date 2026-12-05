// MOD-01 example: three checkouts and a return, showing each object's part.
//
// Ownership: main owns the catalog, ledger, accounts, and desk; the desk
// refers to the catalog and ledger, which are created first and so are
// destroyed after it. Thread safety: single-threaded.
#include "catalog.hpp"
#include "loan_desk.hpp"
#include "loan_ledger.hpp"
#include "member_account.hpp"

#include <iostream>
#include <string_view>

using namespace lld::modeling;

namespace {
std::string_view describe(CheckoutResult result) {
    switch (result) {
        case CheckoutResult::lent: return "lent";
        case CheckoutResult::no_such_copy: return "refused: no such copy";
        case CheckoutResult::not_on_shelf: return "refused: copy is not on the shelf";
        case CheckoutResult::member_may_not_borrow: return "refused: member may not borrow more";
    }
    return "unknown";
}
}  // namespace

int main() {
    // [snippet:usage]
    // The catalog and ledger are created before the desk that refers to
    // them, so they are destroyed after it. Loans last 21 days.
    Catalog catalog;
    catalog.add("C-1", "Dune");
    catalog.add("C-2", "Emma");
    LoanLedger ledger;
    LoanDesk desk(catalog, ledger, 21);

    MemberAccount ada("M-1", 1);  // may hold one item at a time
    MemberAccount alan("M-2", 3);

    // describe() (defined above main) turns a CheckoutResult into text.
    // Day 100: M-1 takes C-1. Then M-2 asks for C-1, which is now out, and
    // M-1 asks for C-2 but already holds their one allowed item.
    std::cout << "M-1 borrows C-1: " << describe(desk.check_out(ada, "C-1", 100)) << '\n';
    std::cout << "M-2 borrows C-1: " << describe(desk.check_out(alan, "C-1", 100)) << '\n';
    std::cout << "M-1 borrows C-2: " << describe(desk.check_out(ada, "C-2", 100)) << '\n';
    // C-1 comes back, so on day 101 M-2 can borrow it. `?:` picks "yes" if
    // check_in returned true, otherwise "no".
    std::cout << "C-1 returned: " << (desk.check_in("C-1") ? "yes" : "no") << '\n';
    std::cout << "M-2 borrows C-1: " << describe(desk.check_out(alan, "C-1", 101)) << '\n';
    // [/snippet:usage]
}
