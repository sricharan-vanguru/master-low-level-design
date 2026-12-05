#pragma once

#include <compare>
#include <stdexcept>
#include <string>

namespace kiosk {

// [snippet:clock]
// A time of day to the minute: 0 is 00:00, 1439 is 23:59. The shop opens
// and closes on the same day, so a promotion never runs past midnight and
// a date is not needed.
struct TimeOfDay {
    int minutes = 0;

    friend constexpr auto operator<=>(const TimeOfDay&, const TimeOfDay&) = default;
};

inline constexpr int minutes_per_day = 24 * 60;

// at(16, 30) is 16:30. Throws std::invalid_argument for a time that does
// not exist, such as at(24, 0) or at(9, 60).
[[nodiscard]] inline TimeOfDay at(int hour, int minute) {
    if (hour < 0 || hour > 23 || minute < 0 || minute > 59) {
        throw std::invalid_argument("no such time of day");
    }
    return {hour * 60 + minute};
}

// "09:05".
[[nodiscard]] inline std::string to_string(TimeOfDay time) {
    const auto two_digits = [](int value) {
        return (value < 10 ? "0" : "") + std::to_string(value);
    };
    return two_digits(time.minutes / 60) + ":" + two_digits(time.minutes % 60);
}

// Where "now" comes from. The queue asks a Clock instead of reading the
// system time itself, so a test can say "it is 17:59" and then "it is
// 18:00" and check the price on each side of a promotion's end, without
// waiting and without a test that passes only at certain hours.
class Clock {
public:
    virtual ~Clock() = default;
    [[nodiscard]] virtual TimeOfDay now() const = 0;
};

// A clock that says whatever it was last set to. Used by the tests and the
// demo. A real kiosk would add a SystemClock whose now() reads the local
// time; it is left out here because nothing in this example could test it.
class ManualClock final : public Clock {
public:
    explicit ManualClock(TimeOfDay start) : now_(start) {}
    [[nodiscard]] TimeOfDay now() const override { return now_; }
    void set(TimeOfDay time) { now_ = time; }

private:
    TimeOfDay now_;
};
// [/snippet:clock]

}  // namespace kiosk
