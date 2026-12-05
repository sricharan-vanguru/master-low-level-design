#pragma once

// [snippet:after]
// After: the thermostat owns the rule. Callers report what happened (a
// reading, a new target) and ask for the result (is the heater on?). How the
// decision is made, and how the numbers are stored, can change without them.
class Thermostat {
public:
    // The allowed range for the target, in degrees Celsius. `static
    // constexpr`: one fixed value shared by every Thermostat, known when the
    // program is compiled. Public, so callers and tests can name the limits.
    static constexpr double lowest_target = 5.0;
    static constexpr double highest_target = 30.0;

    // Throws std::out_of_range unless lowest_target <= target <= highest_target.
    // Both ends are allowed. So a Thermostat with a bad target never exists.
    // `explicit` stops a bare double from silently turning into a Thermostat.
    explicit Thermostat(double target_celsius);

    // Same range check as the constructor. If it throws, the old target is
    // kept. The heater is not switched here: the new target is used from
    // the next on_reading.
    void set_target(double celsius);
    [[nodiscard]] double target() const { return target_; }

    // Records a room reading and decides whether the heater runs. This is
    // "tell": the caller reports what happened, and the thermostat applies
    // its own rule. There is no set_heater_on, so no caller can override it.
    void on_reading(double room_celsius);
    [[nodiscard]] bool heater_on() const { return heater_on_; }

private:
    // Hidden decisions: the size of the band, and that the heater keeps its
    // state inside the band so that it does not switch on and off at every
    // small change.
    // The band is 0.5 degrees either side of the target.
    static constexpr double band_ = 0.5;

    double target_;  // always in range: set only through the range check
    bool heater_on_ = false;  // the heater starts off
};
// [/snippet:after]
