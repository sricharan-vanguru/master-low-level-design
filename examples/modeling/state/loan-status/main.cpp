// MOD-10 example: two loans driven through their state diagram.
//
// Ownership: main owns both loans, as local values.
// Thread safety: single-threaded.
#include "loan.hpp"

#include <iostream>
#include <string_view>

using namespace lld::modeling::state;

namespace {

void show(std::string_view event, bool accepted, const Loan& loan) {
    std::cout << "  " << event << ": " << (accepted ? "" : "refused, still ")
              << to_string(loan.status()) << ", due day " << loan.due_day() << ", fine "
              << loan.fine_cents() << " cents\n";
}

}  // namespace

int main() {
    // [snippet:usage]
    // show (above main) prints the event, whether it was accepted, and the
    // loan afterwards. Each event's bool result goes straight into show, so
    // none is ignored.
    std::cout << "loan A\n";
    Loan a(20);  // due on day 20; each renewal adds 14 days: 34, then 48
    show("renew", a.renew(), a);
    show("renew", a.renew(), a);
    show("renew", a.renew(), a);  // third renewal: guard fails
    show("end of day 48", a.end_of_day(48), a);  // the due day itself: not late yet
    show("end of day 50", a.end_of_day(50), a);
    show("renew", a.renew(), a);  // overdue loans cannot be renewed
    show("give back on day 53", a.give_back(53), a);  // 5 days late: 100 cents

    std::cout << "loan B\n";
    Loan b(20);
    show("report lost", b.report_lost(), b);
    show("end of day 25", b.end_of_day(25), b);  // a lost loan ignores the event
    show("give back on day 30", b.give_back(30), b);  // found after all
    show("give back on day 31", b.give_back(31), b);  // returned is final: refused
    // [/snippet:usage]
}
