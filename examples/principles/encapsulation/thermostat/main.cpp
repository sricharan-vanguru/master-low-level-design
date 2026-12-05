// The same readings, given to the before and after designs.
#include <chrono>
#include <iomanip>
#include <iostream>

#include "before.hpp"
#include "rest_period.hpp"
#include "thermostat.hpp"

namespace {
const char* on_off(bool on) { return on ? "on" : "off"; }
}  // namespace

int main() {
    // [snippet:usage]
    // Five room temperatures, in order. 21.5 is exactly the top edge of the
    // band, where the two "before" copies of the rule disagree.
    const double readings[] = {20.0, 20.4, 21.2, 21.5, 21.6};

    // One before::Thermostat per screen, so each copy of the rule has its
    // own heater state to show. Both start at target 21.0, band 0.5, off.
    before::Thermostat panel_view;
    before::Thermostat app_view;
    Thermostat thermostat{21.0};  // the "after" design, also target 21.0

    std::cout << "room   panel  app    after\n";
    for (const double room : readings) {
        // Every design gets the same reading. The "before" functions apply
        // the rule from outside; the "after" thermostat applies its own.
        before::wall_panel_reading(panel_view, room);
        before::phone_app_reading(app_view, room);
        thermostat.on_reading(room);
        // One row of the table. std::fixed and std::setprecision(1) print
        // one decimal place; std::left with std::setw(7) pads each column
        // to 7 characters. on_off turns true/false into "on"/"off".
        std::cout << std::fixed << std::setprecision(1) << std::left << std::setw(7) << room
                  << std::setw(7) << on_off(panel_view.get_heater_on()) << std::setw(7)
                  << on_off(app_view.get_heater_on()) << on_off(thermostat.heater_on()) << '\n';
    }
    // [/snippet:usage]

    // [snippet:rest-usage]
    using std::chrono::minutes;  // so `minutes` can be written alone below
    // A small local struct: one reading is a time and a room temperature.
    struct Reading {
        minutes at;
        double room;
    };
    const Reading day[] = {
        {minutes{0}, 20.0}, {minutes{5}, 21.6}, {minutes{8}, 20.3},
        {minutes{12}, 20.2}, {minutes{15}, 20.1},
    };

    with_rest::Thermostat resting_thermostat{21.0};
    std::cout << "\nminute room   heater\n";
    for (const Reading& r : day) {
        // The caller now passes the time too: the one new input.
        resting_thermostat.on_reading(r.room, r.at);
        // r.at.count() is the plain number of minutes inside the duration.
        std::cout << std::left << std::setw(7) << r.at.count() << std::setw(7) << r.room
                  << on_off(resting_thermostat.heater_on()) << '\n';
    }
    // [/snippet:rest-usage]
}
