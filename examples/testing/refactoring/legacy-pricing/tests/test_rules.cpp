// Unit tests of the rules, which became possible once each had a name
// (step 2). These are for the final version; each checks one rule with
// numbers worked out by hand.

#include "v5/pricing.hpp"

#include <lld_test.hpp>

#include <chrono>
#include <cmath>

#include <optional>

using std::chrono::Monday;
using std::chrono::Saturday;
using std::chrono::Sunday;
using v5::Parcel;
using v5::QuoteTerms;
using v5::Service;

// [snippet:rule-tests]
// The test helpers come from the site's small test header, lld_test.hpp.
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) records one if
// the two differ, and prints both. A failed check does not stop the test,
// so one run reports every check that failed.
//
// These compare prices, which are doubles, with ==. That is safe here only
// because every expected value is one the code arrives at exactly: amounts
// a double holds exactly, such as 12.00 and 15.00; sums written the same
// way the code computes them (4.50 + 1.10); or final prices that to_charge
// has rounded to the cent, which come out as the same double as the number
// written directly (5.40, 25.87).

// 1 kg has no extra kilogram; 1.01 kg has one started extra kilogram;
// 7.5 kg is rounded up to 8, so 7 extra kilograms at zone 3's 1.75.
LLD_TEST(carriage_charges_each_started_kg_after_the_first) {
    LLD_CHECK_EQ(v5::carriage(1, 1.0), 4.50);
    LLD_CHECK_EQ(v5::carriage(1, 1.01), 4.50 + 1.10);
    LLD_CHECK_EQ(v5::carriage(3, 7.5), 8.25 + 7 * 1.75);
}

// with_service returns an optional. `== std::nullopt` is true when it holds
// nothing (refused); `== 20.00` is true when it holds that price. The second
// and third checks show that only the pair overnight and zone 4 is refused.
LLD_TEST(there_is_no_overnight_service_to_the_islands) {
    LLD_CHECK(v5::with_service(10.00, Service::overnight, 4) == std::nullopt);
    LLD_CHECK(v5::with_service(10.00, Service::overnight, 3) == 20.00);
    LLD_CHECK(v5::with_service(10.00, Service::express, 4) == 15.00);
}

// Monday adds nothing; Saturday adds 2.00; a fragile parcel collected on a
// Sunday gets both surcharges, 3.00 + 2.00.
LLD_TEST(collection_at_the_weekend_costs_extra) {
    LLD_CHECK_EQ(v5::with_handling(10.00, false, Monday), 10.00);
    LLD_CHECK_EQ(v5::with_handling(10.00, false, Saturday), 12.00);
    LLD_CHECK_EQ(v5::with_handling(10.00, true, Sunday), 15.00);
}

// The rule the golden master guarded with only 9 lines. 5.00 less 10% is
// 4.50, under the minimum, so it is raised back to 5.00; had the minimum
// come before the discount, the answer would be 4.50. 6.00 less 10% is
// 5.40, over the minimum, so it stays.
LLD_TEST(the_minimum_charge_applies_after_the_discount) {
    LLD_CHECK_EQ(v5::to_charge(v5::with_fuel_and_discount(5.00, 0, true)), 5.00);  // 4.50 raised
    LLD_CHECK_EQ(v5::to_charge(v5::with_fuel_and_discount(6.00, 0, true)), 5.40);
}

// The four ways the final version refuses a parcel: a zone that does not
// exist (5), too heavy (30.01 kg), a NaN weight (std::nan("") makes one),
// and overnight to the islands. The first and third were priced before the
// fix in step 5.
LLD_TEST(a_parcel_that_cannot_be_sent_has_no_price) {
    // Monday, no fuel surcharge, not a member: terms that add nothing.
    const QuoteTerms terms{Monday, 0, false};
    LLD_CHECK(v5::quote(Parcel{5, 1.0, Service::standard, false}, terms) == std::nullopt);
    LLD_CHECK(v5::quote(Parcel{1, 30.01, Service::standard, false}, terms) == std::nullopt);
    LLD_CHECK(v5::quote(Parcel{1, std::nan(""), Service::standard, false}, terms) == std::nullopt);
    LLD_CHECK(v5::quote(Parcel{4, 1.0, Service::overnight, false}, terms) == std::nullopt);
}

// One parcel through every rule, each step worked out by hand below. It is
// the same parcel as line 1486 of the recording.
LLD_TEST(every_rule_together_worked_by_hand) {
    // 6.00 + 7 x 1.10 = 13.70; express x 1.5 = 20.55; fragile + 3 = 23.55;
    // Saturday + 2 = 25.55; fuel x 1.125 = 28.74375; member x 0.9 =
    // 25.869375; rounded to the cent, 25.87.
    const Parcel parcel{2, 7.5, Service::express, true};
    const QuoteTerms terms{Saturday, 12.5, true};
    LLD_CHECK(v5::quote(parcel, terms) == 25.87);
}
// [/snippet:rule-tests]
