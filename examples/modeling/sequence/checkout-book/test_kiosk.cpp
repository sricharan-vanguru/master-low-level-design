// MOD-09 tests: one test per path through the sequence diagram. Each checks
// which messages had an effect: a loan opened, a copy marked, a receipt
// printed.
#include "kiosk.hpp"

#include <lld_test.hpp>

#include <cstddef>
#include <sstream>

using namespace lld::modeling::sequence;

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure if
// the condition is false, and LLD_CHECK_EQ(actual, expected) records a
// failure unless the two are equal, printing both. They come from the
// site's small test header, lld_test.hpp.

// namespace { ... } with no name keeps the helper private to this file.
namespace {

// Everything a kiosk talks to, created before the kiosk and outliving it.
// Members of a class are created in the order they are declared, and
// destroyed in the reverse order. So `paper` exists before the printer
// that writes to it, and all four collaborators exist before `kiosk`, which
// is destroyed first. Each test builds its own Library, so tests share
// nothing.
struct Library {
    MemberDirectory members;
    Catalog catalog;
    LoanLedger ledger;
    std::ostringstream paper;  // collects the printed receipts as text
    ReceiptPrinter printer;
    Kiosk kiosk;

    // sheets: how much paper the printer starts with. Loans last 14 days.
    // Sam (card C-1, member M-1) may hold only 1 book.
    explicit Library(int sheets)
        : printer(paper, sheets), kiosk(members, catalog, ledger, printer, 14) {
        members.add("C-1", Member{"M-1", "Sam", 1});
        catalog.add("B-1", "Dune");
        catalog.add("B-2", "Emma");
    }
};

}  // namespace

// Every message has its effect: one loan, due on day 10 + 14 = 24; B-1 off
// the shelf; and exactly the expected receipt on the "paper".
LLD_TEST(happy_path_records_the_loan_then_prints) {
    Library library(5);
    LLD_CHECK(library.kiosk.check_out("C-1", "B-1", 10) == Outcome::lent);
    LLD_CHECK_EQ(library.ledger.count_for("M-1"), 1);
    LLD_CHECK_EQ(library.ledger.loans().at(0).due_day, 24);
    LLD_CHECK(!library.catalog.is_on_shelf("B-1"));
    LLD_CHECK_EQ(library.paper.str(), std::string("Receipt: Sam | Dune | due day 24\n"));
}

// An unknown card stops at the first question: the copy stays on the
// shelf, no loan is opened, and nothing is printed.
LLD_TEST(unknown_card_stops_before_any_other_message) {
    Library library(5);
    LLD_CHECK(library.kiosk.check_out("C-404", "B-1", 10) == Outcome::unknown_card);
    LLD_CHECK(library.catalog.is_on_shelf("B-1"));
    LLD_CHECK(library.ledger.loans().empty());
    LLD_CHECK_EQ(library.printer.printed(), 0);
}

// A second member, Kim, borrows B-1 first. Sam's request for B-1 (now out)
// and for B-9 (not in the catalog) are both refused as not_on_shelf, and
// leave only Kim's loan and Kim's one receipt.
LLD_TEST(copy_not_on_shelf_changes_nothing) {
    Library library(5);
    library.members.add("C-2", Member{"M-2", "Kim", 3});
    LLD_CHECK(library.kiosk.check_out("C-2", "B-1", 10) == Outcome::lent);
    LLD_CHECK(library.kiosk.check_out("C-1", "B-1", 11) == Outcome::not_on_shelf);
    LLD_CHECK(library.kiosk.check_out("C-1", "B-9", 11) == Outcome::not_on_shelf);  // unknown
    LLD_CHECK_EQ(library.ledger.loans().size(), std::size_t{1});
    LLD_CHECK_EQ(library.ledger.count_for("M-1"), 0);
    LLD_CHECK_EQ(library.printer.printed(), 1);
}

// Sam's limit is 1: the first book is lent, the second refused. B-2 stays
// on the shelf, and only the first receipt was printed.
LLD_TEST(loan_limit_changes_nothing) {
    Library library(5);
    LLD_CHECK(library.kiosk.check_out("C-1", "B-1", 10) == Outcome::lent);
    LLD_CHECK(library.kiosk.check_out("C-1", "B-2", 10) == Outcome::at_loan_limit);
    LLD_CHECK(library.catalog.is_on_shelf("B-2"));
    LLD_CHECK_EQ(library.ledger.count_for("M-1"), 1);
    LLD_CHECK_EQ(library.printer.printed(), 1);
}

// No paper at all. The loan and the shelf change still happen, because they
// come before printing; only the receipt is missing.
LLD_TEST(printer_fault_after_the_loan_keeps_the_loan) {
    Library library(0);
    LLD_CHECK(library.kiosk.check_out("C-1", "B-1", 10) == Outcome::lent_without_receipt);
    LLD_CHECK_EQ(library.ledger.count_for("M-1"), 1);
    LLD_CHECK(!library.catalog.is_on_shelf("B-1"));
    LLD_CHECK(library.paper.str().empty());
}
// [/snippet:tests]
