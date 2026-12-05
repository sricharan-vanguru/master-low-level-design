// MOD-07 example: a theatre's box office, second iteration.
//
// Ownership: main owns the box office, which owns the events and tickets.
// Thread safety: single-threaded.
#include "tickets.hpp"

#include <iostream>
#include <string_view>

using namespace lld::concepts;

namespace {

std::string_view text(Sale::Result result) {
    switch (result) {
        case Sale::Result::sold: return "sold";
        case Sale::Result::no_such_event: return "refused: no such event";
        case Sale::Result::too_late: return "refused: the event has started";
        case Sale::Result::not_enough_seats: return "refused: not enough seats";
    }
    return "unknown";
}

std::string_view text(Return::Result result) {
    switch (result) {
        case Return::Result::refunded: return "refunded";
        case Return::Result::no_such_ticket: return "refused: no such ticket";
        case Return::Result::too_late: return "refused: less than 24 hours to go";
    }
    return "unknown";
}

}  // namespace

int main() {
    // [snippet:usage]
    BoxOffice office;
    const EventId play{1};
    // Three seats at 2'500 cents ($25.00) each. The ' in 2'500 is only a
    // digit separator for readability. The Event is moved into the office.
    // text(), defined above main, turns a result into the words printed.
    //
    // The story, in order (the deadline for returns is 100 - 24 = 76):
    // 1. Customer 7 buys two of the three seats at hour 10: tickets 1 and 2.
    // 2. Customer 8 asks for two when only one is left, and gets none.
    // 3. Ticket 1 (first.tickets.at(0); at() checks the index and would throw
    //    if the sale had issued no tickets) is returned at hour 50, before
    //    the deadline. Ticket 2 is brought back at hour 90, after it.
    // 4. The returned seat makes two free, so customer 8's second try works.
    // 5. `*office.summary(play)` takes the SalesSummary out of the optional
    //    and copies it into `totals`. Safe because the event certainly
    //    exists; `*` on an empty optional would be undefined behaviour.
    office.add_event(play, Event{"The Tempest", 100, 3, 2'500});  // starts at hour 100

    const Sale first = office.sell(play, CustomerId{7}, 2, 10);
    std::cout << "customer 7 buys 2: " << text(first.result) << '\n';
    std::cout << "customer 8 buys 2: " << text(office.sell(play, CustomerId{8}, 2, 11).result)
              << '\n';

    const Return early = office.take_back(first.tickets.at(0), 50);
    std::cout << "return at hour 50: " << text(early.result) << ", " << early.refund_cents
              << " cents\n";
    std::cout << "return at hour 90: " << text(office.take_back(first.tickets.at(1), 90).result)
              << '\n';
    std::cout << "customer 8 buys 2: " << text(office.sell(play, CustomerId{8}, 2, 91).result)
              << '\n';

    const SalesSummary totals = *office.summary(play);
    std::cout << "sold " << totals.sold << ", remaining " << totals.remaining << ", revenue "
              << totals.revenue_cents << " cents\n";
    // [/snippet:usage]
}
