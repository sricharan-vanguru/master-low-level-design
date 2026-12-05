// MOD-07 tests: the behaviour from the problem statement, one rule per test.
#include "tickets.hpp"

#include <lld_test.hpp>

#include <cstdint>
#include <stdexcept>

using namespace lld::concepts;

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure if
// the condition is false; LLD_CHECK_EQ(actual, expected) does the same for
// `actual == expected` and prints both values when they differ;
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type. They come from the site's small test header, lld_test.hpp.
//
// What the first three tests prove:
// - a_sale_is_all_or_nothing: asking for 4 of 3 seats sells none (sold stays
//   0); asking for exactly 3 sells all three and issues three ticket
//   numbers. size() returns a std::size_t, so the expected count is written
//   as std::size_t{3}, keeping both sides of == the same type.
// - sales_close_when_the_event_starts: hour 99 is the last hour to buy; at
//   hour 100 the show has started.
// - returns_are_allowed_up_to_24_hours_before: the deadline is 100 - 24 =
//   76. A return at 76 gets the full price back; at 77 it is refused, so
//   only one of the two seats is given back.
//
// namespace { ... } with no name keeps these helpers private to this file.
namespace {

// The one event every test uses. constexpr: a constant fixed at compile time.
constexpr EventId show{1};

// Copies the summary out of the optional, so that checks do not refer into a
// temporary that has already been destroyed. value() takes the summary out
// of the optional, and throws std::bad_optional_access if it is empty.
SalesSummary summary_of(const BoxOffice& office) { return office.summary(show).value(); }

// A box office with one event, `show`: starts at hour 100, `capacity` seats,
// 1'000 cents each. Returned by value; the office is moved out, not shared.
BoxOffice office_with_show(int capacity) {
    BoxOffice office;
    office.add_event(show, Event{"Show", 100, capacity, 1'000});
    return office;
}

}  // namespace

LLD_TEST(a_sale_is_all_or_nothing) {
    BoxOffice office = office_with_show(3);
    LLD_CHECK(office.sell(show, CustomerId{1}, 4, 0).result == Sale::Result::not_enough_seats);
    LLD_CHECK_EQ(summary_of(office).sold, 0);
    const Sale sale = office.sell(show, CustomerId{1}, 3, 0);
    LLD_CHECK(sale.result == Sale::Result::sold);
    LLD_CHECK_EQ(sale.tickets.size(), std::size_t{3});
    LLD_CHECK_EQ(summary_of(office).remaining, 0);
}

LLD_TEST(sales_close_when_the_event_starts) {
    BoxOffice office = office_with_show(3);
    LLD_CHECK(office.sell(show, CustomerId{1}, 1, 99).result == Sale::Result::sold);
    LLD_CHECK(office.sell(show, CustomerId{1}, 1, 100).result == Sale::Result::too_late);
}

LLD_TEST(returns_are_allowed_up_to_24_hours_before) {
    BoxOffice office = office_with_show(3);
    const Sale sale = office.sell(show, CustomerId{1}, 2, 0);
    const Return last_chance = office.take_back(sale.tickets.at(0), 76);  // exactly 24 hours
    LLD_CHECK(last_chance.result == Return::Result::refunded);
    LLD_CHECK_EQ(last_chance.refund_cents, std::int64_t{1'000});
    LLD_CHECK(office.take_back(sale.tickets.at(1), 77).result == Return::Result::too_late);
    LLD_CHECK_EQ(summary_of(office).sold, 1);
}

// The record is erased on the first return, so the second finds nothing and
// the seat count is not given back twice.
LLD_TEST(a_returned_ticket_cannot_be_returned_again) {
    BoxOffice office = office_with_show(3);
    const Sale sale = office.sell(show, CustomerId{1}, 1, 0);
    LLD_CHECK(office.take_back(sale.tickets.at(0), 0).result == Return::Result::refunded);
    LLD_CHECK(office.take_back(sale.tickets.at(0), 0).result == Return::Result::no_such_ticket);
    LLD_CHECK_EQ(summary_of(office).sold, 0);
}

// The refusals the statement leaves implicit: an unknown event is an answer
// (no_such_event, and an empty summary); a quantity of 0 and a repeated
// event ID are caller bugs, so they throw.
LLD_TEST(unknown_events_and_bad_quantities) {
    BoxOffice office = office_with_show(3);
    LLD_CHECK(office.sell(EventId{9}, CustomerId{1}, 1, 0).result == Sale::Result::no_such_event);
    LLD_CHECK(!office.summary(EventId{9}));  // an empty optional converts to false
    // sell is [[nodiscard]]; static_cast<void> says "result ignored on purpose".
    LLD_CHECK_THROWS(static_cast<void>(office.sell(show, CustomerId{1}, 0, 0)),
                     std::invalid_argument);
    LLD_CHECK_THROWS(office.add_event(show, Event{"Again", 1, 1, 0}), std::invalid_argument);
}

// Event alone, with no BoxOffice: no call can push the count below 0 or
// above the capacity of 2.
LLD_TEST(an_event_keeps_its_seat_count_in_range) {
    Event event{"Show", 100, 2, 1'000};
    LLD_CHECK(!event.reserve(0));
    LLD_CHECK(!event.reserve(-1));
    event.release_one();  // nothing sold yet: no change
    LLD_CHECK_EQ(event.sold(), 0);
    LLD_CHECK(event.reserve(2));
    LLD_CHECK(!event.reserve(1));
    LLD_CHECK_EQ(event.remaining(), 0);
}
// [/snippet:tests]
