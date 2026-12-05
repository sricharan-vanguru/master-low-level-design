#include <chrono>
#include <stdexcept>

#include "lld_test.hpp"
#include "rest_period.hpp"
#include "thermostat.hpp"

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from the
// site's small test header, lld_test.hpp.

// Target 21.0, so the band is 20.5 to 21.5. 20.4 is just below it.
LLD_TEST(heats_when_the_room_is_below_the_band) {
    Thermostat t{21.0};
    t.on_reading(20.4);
    LLD_CHECK(t.heater_on());
}

// Both edges of the band count as inside, and inside means "no change":
// on stays on at 21.5, and off stays off at 20.5.
LLD_TEST(keeps_its_state_inside_the_band) {
    Thermostat t{21.0};
    t.on_reading(20.0);  // below the band: on
    t.on_reading(21.5);  // exactly at the top edge: still inside
    LLD_CHECK(t.heater_on());
    t.on_reading(21.6);  // above the band: off
    LLD_CHECK(!t.heater_on());
    t.on_reading(20.5);  // exactly at the bottom edge: still inside
    LLD_CHECK(!t.heater_on());
}

// set_target changes the target only. The heater, on after 20.0, stays on
// until the next reading, which is judged against the new band (17.5 to
// 18.5): 20.0 is above it, so the heater goes off.
LLD_TEST(a_new_target_applies_from_the_next_reading) {
    Thermostat t{21.0};
    t.on_reading(20.0);
    t.set_target(18.0);
    LLD_CHECK(t.heater_on());  // not switched by set_target itself
    t.on_reading(20.0);
    LLD_CHECK(!t.heater_on());
}

// A refused target throws and leaves the thermostat as it was. Building a
// Thermostat with a bad target throws too, so no object is created.
LLD_TEST(a_target_out_of_range_is_rejected_and_the_old_one_kept) {
    Thermostat t{21.0};
    LLD_CHECK_THROWS(t.set_target(45.0), std::out_of_range);
    LLD_CHECK_THROWS(Thermostat{-3.0}, std::out_of_range);
    LLD_CHECK(t.target() == 21.0);
}

// 5.0 and 30.0 themselves are accepted; just past either end is refused.
LLD_TEST(the_range_includes_both_ends) {
    Thermostat t{Thermostat::lowest_target};
    t.set_target(Thermostat::highest_target);
    LLD_CHECK(t.target() == 30.0);
    LLD_CHECK_THROWS(t.set_target(30.5), std::out_of_range);
    LLD_CHECK_THROWS(t.set_target(4.5), std::out_of_range);
}
// [/snippet:tests]

// [snippet:rest-tests]
// The edge of the rest period: 9 minutes after switching off is too soon,
// and exactly 10 minutes is enough (resting() uses `<`).
LLD_TEST(stays_off_for_the_minimum_rest_after_switching_off) {
    using std::chrono::minutes;
    with_rest::Thermostat t{21.0};
    t.on_reading(20.0, minutes{0});  // cold: on
    t.on_reading(21.6, minutes{5});  // switches off at minute 5
    t.on_reading(20.0, minutes{14});  // cold, but only 9 minutes later
    LLD_CHECK(!t.heater_on());
    t.on_reading(20.0, minutes{15});  // 10 minutes: rest is over
    LLD_CHECK(t.heater_on());
}

// switched_off_at_ starts empty, so a thermostat that has never switched
// off is not resting, even at minute 0.
LLD_TEST(the_first_switch_on_does_not_wait) {
    with_rest::Thermostat t{21.0};
    t.on_reading(19.0, std::chrono::minutes{0});
    LLD_CHECK(t.heater_on());
}
// [/snippet:rest-tests]
