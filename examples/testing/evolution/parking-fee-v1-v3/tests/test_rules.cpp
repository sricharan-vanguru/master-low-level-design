// The rules of each version, checked with prices worked out by hand. The
// comparison tests show that a change kept what it should; these show that
// each version does what its own rules say, which no earlier version can.
#include "lld_test.hpp"
#include "start/fee.hpp"
#include "v1/fee.hpp"
#include "v2/fee.hpp"
#include "v3/fee.hpp"

#include <chrono>
#include <stdexcept>

using namespace std::chrono;

namespace {
// Friday 13 March 2026, at a time of day, on the car park's clock.
local_time<minutes> at(minutes time_of_day) {
    return local_days{2026y / March / 13} + time_of_day;
}
}  // namespace

LLD_TEST(start_bills_started_hours_up_to_a_cap_per_24_hours) {
    const auto noon = at(12h);
    LLD_CHECK_EQ(start::parking_fee({noon, noon + 15min}), 0);
    LLD_CHECK_EQ(start::parking_fee({noon, noon + 16min}), 300);
    LLD_CHECK_EQ(start::parking_fee({noon, noon + 6h}), 1'800);
    LLD_CHECK_EQ(start::parking_fee({noon, noon + 6h + 1min}), 1'800);
    LLD_CHECK_EQ(start::parking_fee({noon, noon + 24h}), 1'800);
    LLD_CHECK_EQ(start::parking_fee({noon, noon + 24h + 1min}), 2'100);
    LLD_CHECK_THROWS(start::parking_fee({noon, noon - 1min}), std::invalid_argument);
}

LLD_TEST(v1_motorcycles_pay_half_and_vans_half_as_much_again) {
    const auto noon = at(12h);
    LLD_CHECK_EQ(v1::parking_fee({noon, noon + 2h}), 600);
    LLD_CHECK_EQ(v1::parking_fee({noon, noon + 2h, v1::Vehicle::motorcycle}), 300);
    LLD_CHECK_EQ(v1::parking_fee({noon, noon + 2h, v1::Vehicle::van}), 900);
    LLD_CHECK_EQ(v1::parking_fee({noon, noon + 10h, v1::Vehicle::van}), 2'700);
    LLD_CHECK_EQ(v1::parking_fee({noon, noon + 10h, v1::Vehicle::motorcycle}), 900);
    LLD_CHECK_EQ(v1::parking_fee({noon, noon + 15min, v1::Vehicle::motorcycle}), 0);
}

// [snippet:v2-rules]
// Prices worked out by hand from change 2's rule: each billed hour belongs
// to the calendar day on which it starts, and each day is capped at 18.00
// for a car. at(t) is a time t after midnight on Friday 13 March 2026, so
// at(24h + 10h) is 10:00 on Saturday. LLD_CHECK_EQ(actual, expected)
// records a failure, with both values, if they differ.
LLD_TEST(v2_caps_each_calendar_day) {
    // 20:00 to 10:00: four hours on the first day, then ten, capped at 18.00.
    LLD_CHECK_EQ(v2::parking_fee({at(20h), at(24h + 10h)}), 1'200 + 1'800);
    // The same stay under v1, which caps 24 hours from entry: 14 hours in
    // one period, capped once. This is the stay that motivated change 2.
    LLD_CHECK_EQ(v1::parking_fee({at(20h), at(24h + 10h)}), 1'800);
    // 10:00 to 10:00: fourteen hours on the first day and ten on the
    // second, each day capped.
    LLD_CHECK_EQ(v2::parking_fee({at(10h), at(24h + 10h)}), 1'800 + 1'800);
    // An hour that starts before midnight is billed to the day it starts in.
    // 23:30 to 00:30 is one hour, starting on Friday: 3.00.
    LLD_CHECK_EQ(v2::parking_fee({at(23h + 30min), at(24h + 30min)}), 300);
    // 23:30 to 01:00 is two started hours, 23:30 on Friday and 00:30 on
    // Saturday: 3.00 on each day.
    LLD_CHECK_EQ(v2::parking_fee({at(23h + 30min), at(25h)}), 600);
    // Six hours in one day reach the cap exactly: 6 x 3.00 = 18.00.
    LLD_CHECK_EQ(v2::parking_fee({at(10h), at(16h)}), 1'800);
}
// [/snippet:v2-rules]

// [snippet:station-rules]
// The station tariff, by hand: 10 minutes free, then half-hour steps at
// 0.50, or 1.50 from 07:00 to 19:00, at most 12.00 a day for a car.
LLD_TEST(the_station_bills_half_hours_at_the_band_where_each_starts) {
    // A reference to the one station tariff object; nothing is copied.
    const v3::Tariff& station = v3::station();
    // 10 minutes is within the grace period; 11 minutes is one step at
    // 12:00, a peak price.
    LLD_CHECK_EQ(v3::parking_fee({at(12h), at(12h + 10min)}, station), 0);
    LLD_CHECK_EQ(v3::parking_fee({at(12h), at(12h + 11min)}, station), 150);
    // 06:30 off peak, then 07:00 and 07:30 at the peak price.
    LLD_CHECK_EQ(v3::parking_fee({at(6h + 30min), at(8h)}, station), 50 + 150 + 150);
    // The same stay on a motorcycle: half of each step's price.
    LLD_CHECK_EQ(v3::parking_fee({at(6h + 30min), at(8h), v3::Vehicle::motorcycle}, station),
                 25 + 75 + 75);
    // 18:59 is still in the peak; 19:29 is not. A step is priced by the
    // band it starts in, even when most of it falls in the next band.
    LLD_CHECK_EQ(v3::parking_fee({at(18h + 59min), at(19h + 30min)}, station), 150 + 50);
    // 18:00 to 21:00: two peak steps (18:00, 18:30), then four off peak.
    LLD_CHECK_EQ(v3::parking_fee({at(18h), at(21h)}, station), 2 * 150 + 4 * 50);
    // Twenty peak half hours, capped: 20 x 1.50 is 30.00, but a day costs at
    // most 12.00.
    LLD_CHECK_EQ(v3::parking_fee({at(8h), at(18h)}, station), 1'200);
    // 22:00 to 08:00: four half hours on the first day; fourteen off peak
    // and two at the peak on the second.
    LLD_CHECK_EQ(v3::parking_fee({at(22h), at(24h + 8h)}, station), 4 * 50 + 14 * 50 + 2 * 150);
}
// [/snippet:station-rules]

LLD_TEST(a_tariff_refuses_bands_it_cannot_price_with) {
    LLD_CHECK_THROWS(v3::Tariff(10min, 30min, {}, 1'200), std::invalid_argument);
    LLD_CHECK_THROWS(v3::Tariff(10min, 30min, {{1h, 50}}, 1'200), std::invalid_argument);
    LLD_CHECK_THROWS(v3::Tariff(10min, 30min, {{0min, 50}, {7h, 150}, {7h, 50}}, 1'200),
                     std::invalid_argument);
    LLD_CHECK_THROWS(v3::Tariff(10min, 30min, {{0min, 50}, {24h, 150}}, 1'200), std::invalid_argument);
    LLD_CHECK_THROWS(v3::Tariff(10min, 0min, {{0min, 50}}, 1'200), std::invalid_argument);
    LLD_CHECK_THROWS(v3::Tariff(10min, 30min, {{0min, -50}}, 1'200), std::invalid_argument);
    LLD_CHECK_THROWS(v3::parking_fee({at(12h), at(11h)}, v3::station()), std::invalid_argument);
}
