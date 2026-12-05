#include "thermostat.hpp"

#include <stdexcept>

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

// [snippet:on-reading]
// The one copy of the heating rule. With target_ 21.0 and band_ 0.5:
// - below 20.5: too cold, so the heater goes on;
// - above 21.5: too warm, so the heater goes off;
// - from 20.5 to 21.5, both ends included: no branch runs, so heater_on_
//   keeps whatever it was. This gap (hysteresis) stops the heater from
//   flicking on and off when the room hovers around the target.
// Strict `<` and `>` are what make both edges count as inside the band.
void Thermostat::on_reading(double room_celsius) {
    if (room_celsius < target_ - band_) {
        heater_on_ = true;
    } else if (room_celsius > target_ + band_) {
        heater_on_ = false;
    }
    // Inside the band: keep the current state.
}
// [/snippet:on-reading]
