#pragma once

#include <chrono>
#include <optional>

// [snippet:rest-period]
// The change: once the heater switches off, it must stay off for at least
// ten minutes. Only the thermostat changes; callers now say when each
// reading was taken.
namespace with_rest {

class Thermostat {
public:
    static constexpr double lowest_target = 5.0;
    static constexpr double highest_target = 30.0;

    // Throws std::out_of_range unless lowest_target <= target <= highest_target.
    explicit Thermostat(double target_celsius);

    void set_target(double celsius);
    [[nodiscard]] double target() const { return target_; }

    // `now` is the time of the reading, from any fixed starting point.
    // Precondition: readings arrive in time order (not checked).
    // std::chrono::minutes is a count of whole minutes with its own type, so
    // a temperature (a double) cannot be passed by mistake where a time goes.
    void on_reading(double room_celsius, std::chrono::minutes now);
    [[nodiscard]] bool heater_on() const { return heater_on_; }

private:
    static constexpr double band_ = 0.5;
    static constexpr std::chrono::minutes minimum_rest_{10};  // a hidden decision

    // True while fewer than minimum_rest_ minutes have passed since the
    // heater last switched off. Private: callers never need to ask.
    [[nodiscard]] bool resting(std::chrono::minutes now) const;

    double target_;
    bool heater_on_ = false;
    // When the heater last went from on to off. std::optional holds either a
    // time or nothing; a new optional holds nothing (std::nullopt).
    std::optional<std::chrono::minutes> switched_off_at_;  // empty: never switched off
};

}  // namespace with_rest
// [/snippet:rest-period]
