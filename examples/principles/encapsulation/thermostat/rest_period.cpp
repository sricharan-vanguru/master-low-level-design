#include "rest_period.hpp"

#include <stdexcept>

namespace with_rest {

namespace {
double checked(double celsius) {
    if (!(celsius >= Thermostat::lowest_target && celsius <= Thermostat::highest_target)) {
        throw std::out_of_range("target must be between 5 and 30 degrees");
    }
    return celsius;
}
}  // namespace

Thermostat::Thermostat(double target_celsius) : target_(checked(target_celsius)) {}

void Thermostat::set_target(double celsius) { target_ = checked(celsius); }

// [snippet:rest-on-reading]
// The same band rule as before, with two small edits marked below.
void Thermostat::on_reading(double room_celsius, std::chrono::minutes now) {
    if (room_celsius < target_ - band_) {
        // Edit 1: too cold, but switch on only if the rest period is over.
        // While resting, nothing changes: the heater stays off. (If it is
        // already on, it was not resting, so it simply stays on.)
        if (!resting(now)) heater_on_ = true;
    } else if (room_celsius > target_ + band_) {
        // Edit 2: remember the time, but only on a real switch from on to
        // off. A warm reading while already off must not restart the rest.
        if (heater_on_) switched_off_at_ = now;
        heater_on_ = false;
    }
    // Inside the band: keep the current state.
}

// Reads as: "it has switched off at some time, and less than ten minutes
// have passed since then". An empty optional converts to false, and `&&`
// stops at a false left side, so *switched_off_at_ (the time inside the
// optional) is read only when there is one. A thermostat that has never
// switched off is not resting. Because the test is `<`, at exactly ten
// minutes the rest is over.
bool Thermostat::resting(std::chrono::minutes now) const {
    return switched_off_at_ && now - *switched_off_at_ < minimum_rest_;
}
// [/snippet:rest-on-reading]

}  // namespace with_rest
