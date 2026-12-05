// Each version compared with the one before it, over the same 378 stays.
// The earlier version is the oracle: where a change was meant to keep a
// price, the two must agree, and a disagreement names the stay.
#include "grid.hpp"
#include "lld_test.hpp"
#include "start/fee.hpp"
#include "v1/fee.hpp"
#include "v2-prep/fee.hpp"
#include "v2/fee.hpp"
#include "v3/fee.hpp"

#include <chrono>
#include <cstdint>
#include <iostream>

namespace {

// Prints a stay whose two prices differ, and counts it.
void compare(const grid::Case& c, std::int64_t now, std::int64_t before, int& differences) {
    if (now != before) {
        std::cout << "  " << grid::describe(c) << ": " << now << " instead of " << before << '\n';
        ++differences;
    }
}

}  // namespace

// [snippet:compat]
// LLD_TEST(name) defines one test; LLD_CHECK_EQ(actual, expected) records a
// failure, printing both values, if they differ. Both come from the site's
// small test header, lld_test.hpp.
//
// grid::cases() is the list of 378 stays (entry, exit, kind of vehicle).
// compare(c, now, before, differences) prints the stay and adds one to
// `differences` when the two prices are not equal; `differences` is passed
// by reference, so compare can count into it. Each test then expects 0.
//
// Change 1: for every car stay, v1 must charge exactly what start charged.
LLD_TEST(adding_vehicles_left_car_prices_alone) {
    int differences = 0;
    for (const grid::Case& c : grid::cases()) {
        // Only cars: start knows nothing else. {c.entry, c.exit} builds a
        // v1::Stay for the first call and a start::Stay for the second; the
        // v1 one gets the default vehicle, a car, exactly as an old caller
        // would.
        if (c.vehicle == grid::Kind::car) {
            compare(c, v1::parking_fee({c.entry, c.exit}), start::parking_fee({c.entry, c.exit}),
                    differences);
        }
    }
    LLD_CHECK_EQ(differences, 0);
}

// The preparing refactoring for change 2: over every stay and every
// vehicle, v2-prep must charge exactly what v1 charged.
LLD_TEST(grouping_hours_into_periods_changed_no_price) {
    int differences = 0;
    for (const grid::Case& c : grid::cases()) {
        // Each version has its own Vehicle type, so grid::as<T> converts the
        // grid's vehicle into version T's (the three names are in the same
        // order in every version, so a car stays a car).
        compare(c, v2_prep::parking_fee({c.entry, c.exit, grid::as<v2_prep::Vehicle>(c.vehicle)}),
                v1::parking_fee({c.entry, c.exit, grid::as<v1::Vehicle>(c.vehicle)}), differences);
    }
    LLD_CHECK_EQ(differences, 0);
}
// [/snippet:compat]

// [snippet:scope]
// Change 2 was meant to change some prices, but only of stays whose billed
// hours start on more than one calendar day.
// So it compares only those stays, and expects v2 to agree with v2-prep on
// every one of them. The other stays are left to the hand-worked tests.
LLD_TEST(calendar_day_caps_change_only_stays_over_midnight) {
    using namespace std::chrono;
    int differences = 0;
    for (const grid::Case& c : grid::cases()) {
        // How many hours are billed: the length rounded up to whole hours
        // (adding 59 minutes before dividing rounds up, as in the fee).
        const auto started_hours = (c.exit - c.entry + 59min) / 1h;
        // When the last billed hour starts: entry plus (that count - 1)
        // hours. A stay of no time bills nothing, so the ?: uses entry itself.
        const grid::Time last_hour = c.entry + hours{started_hours > 0 ? started_hours - 1 : 0};
        // floor<days> rounds a time down to the midnight before it. Same
        // midnight for the first and the last billed hour: every billed hour
        // starts on one calendar day, so change 2 must not alter the price.
        if (floor<days>(last_hour) == floor<days>(c.entry)) {
            compare(c, v2::parking_fee({c.entry, c.exit, grid::as<v2::Vehicle>(c.vehicle)}),
                    v2_prep::parking_fee({c.entry, c.exit, grid::as<v2_prep::Vehicle>(c.vehicle)}),
                    differences);
        }
    }
    LLD_CHECK_EQ(differences, 0);
}
// [/snippet:scope]

LLD_TEST(the_city_centre_tariff_keeps_change_2_prices) {
    int differences = 0;
    for (const grid::Case& c : grid::cases()) {
        compare(c,
                v3::parking_fee({c.entry, c.exit, grid::as<v3::Vehicle>(c.vehicle)}, v3::city_centre()),
                v2::parking_fee({c.entry, c.exit, grid::as<v2::Vehicle>(c.vehicle)}), differences);
    }
    LLD_CHECK_EQ(differences, 0);
}

// The deprecated signature is still part of the interface until its last
// caller moves, so it keeps a test. The pragmas silence the warning that
// any other caller sees.
LLD_TEST(the_old_signature_means_the_city_centre) {
    int differences = 0;
    for (const grid::Case& c : grid::cases()) {
        const v3::Stay stay{c.entry, c.exit, grid::as<v3::Vehicle>(c.vehicle)};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
        const v3::Cents old_way = v3::parking_fee(stay);
#pragma GCC diagnostic pop
        compare(c, old_way, v3::parking_fee(stay, v3::city_centre()), differences);
    }
    LLD_CHECK_EQ(differences, 0);
}
