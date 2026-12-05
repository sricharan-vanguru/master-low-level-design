// MOD-09 example: five checkouts at a kiosk, one for each path through
// Kiosk::check_out.
//
// Ownership: main owns every object; the kiosk only refers to them, so it is
// declared last and destroyed first.
// Thread safety: single-threaded.
#include "kiosk.hpp"

#include <iostream>
#include <string>

using namespace lld::modeling::sequence;

int main() {
    // [snippet:usage]
    MemberDirectory members;
    // Card C-100 belongs to Robin, member M-1, who may hold 2 books at once.
    members.add("C-100", Member{"M-1", "Robin", 2});

    Catalog catalog;
    catalog.add("B-1", "Dune");
    catalog.add("B-2", "Emma");
    catalog.add("B-3", "Ulysses");

    LoanLedger ledger;
    ReceiptPrinter printer(std::cout, 1);  // one sheet of paper left
    Kiosk kiosk(members, catalog, ledger, printer, 14);  // 14-day loans, created last

    // A small helper (a lambda) for one attempt on day 10: it checks out
    // and prints the outcome. [&] lets it use `kiosk` from main by
    // reference, without copying it.
    auto attempt = [&](const std::string& card, const std::string& barcode) {
        const Outcome outcome = kiosk.check_out(card, barcode, 10);  // may print a receipt
        std::cout << card << ' ' << barcode << ": " << describe(outcome) << '\n';
    };
    attempt("C-100", "B-1");  // prints the receipt first, then "lent"
    attempt("C-999", "B-2");  // no member has card C-999
    attempt("C-100", "B-1");  // B-1 was lent by the first attempt
    attempt("C-100", "B-2");  // no paper left
    attempt("C-100", "B-3");  // Robin already has 2 loans
    std::cout << "open loans: " << ledger.loans().size() << '\n';  // B-1 and B-2
    // [/snippet:usage]
}
