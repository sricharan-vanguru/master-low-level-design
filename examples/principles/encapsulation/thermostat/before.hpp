#pragma once

// [snippet:before]
// Before: every field is private and has a getter and a setter. It looks
// encapsulated, but the class decides nothing. Every caller must know the
// rule that turns a room reading into "heater on" or "heater off".
namespace before {

// The "before" thermostat stores three numbers and nothing more. Each
// field has a getter (get_...) that reads it and a setter (set_...) that
// overwrites it with whatever the caller passes. No setter checks its
// value: set_target(80.0) or set_band(-3.0) is accepted, and
// set_heater_on(true) switches the heater on whatever the room is like.
// So the private section protects nothing; it only adds typing.
class Thermostat {
public:
    [[nodiscard]] double get_target() const { return target_; }
    void set_target(double celsius) { target_ = celsius; }

    [[nodiscard]] double get_band() const { return band_; }
    void set_band(double celsius) { band_ = celsius; }

    [[nodiscard]] bool get_heater_on() const { return heater_on_; }
    void set_heater_on(bool on) { heater_on_ = on; }

private:
    // Default member initialisers: a new before::Thermostat starts at a
    // target of 21.0 degrees, a band of 0.5 degrees either side, and the
    // heater off. (Its constructor takes no arguments.)
    double target_ = 21.0;
    double band_ = 0.5;
    bool heater_on_ = false;
};

// The wall panel's copy of the rule. It takes the thermostat by reference
// (Thermostat&) so it can change that very object, not a copy. The rule:
// below the band (under target - band) switch on; above the band (over
// target + band) switch off; inside the band, neither `if` fires, so the
// heater keeps its state. With target 21.0 and band 0.5, the band runs
// from 20.5 to 21.5, and a reading of exactly 21.5 counts as inside.
// `inline` lets a function be defined in a header that many files include.
inline void wall_panel_reading(Thermostat& t, double room) {
    if (room < t.get_target() - t.get_band()) t.set_heater_on(true);
    if (room > t.get_target() + t.get_band()) t.set_heater_on(false);
}

// The phone app's copy, written later by someone else. It differs at the
// edge of the band: >= instead of >. So at exactly 21.5 the app switches the
// heater off while the panel leaves it as it was (on, in the example run):
// the same reading can give two answers. Nothing in the class can stop this, because the rule lives in
// each caller instead of in Thermostat. That is the flaw.
inline void phone_app_reading(Thermostat& t, double room) {
    if (room < t.get_target() - t.get_band()) t.set_heater_on(true);
    if (room >= t.get_target() + t.get_band()) t.set_heater_on(false);
}

}  // namespace before
// [/snippet:before]
