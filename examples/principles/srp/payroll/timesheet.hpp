#pragma once

#include <array>
#include <string>

#include "day.hpp"

// [snippet:timesheet]
// Facts only: who worked how long on which day this week. No pay rules,
// no workload rules, no file formats, so no group's change lands here
// unless the facts themselves change.
//
// Invariant (a rule that is true for every Timesheet you can get hold
// of): the name is not empty, and no day holds more than 24 * 60 = 1440
// minutes. The constructor and add_shift check it, so code that reads a
// Timesheet never has to.
class Timesheet {
public:
    // Throws std::invalid_argument if the name is empty. `explicit` stops a
    // plain string being turned into a Timesheet without anyone asking.
    explicit Timesheet(std::string employee);

    // Adds minutes to that day's total. Throws std::invalid_argument if
    // minutes < 1, or if the day would then have more than 24 hours. The
    // check comes before the change, so a refused shift leaves the
    // timesheet exactly as it was.
    void add_shift(Day day, int minutes);

    // A const reference: the caller reads the stored name without a copy.
    // It stays valid only while this Timesheet exists.
    [[nodiscard]] const std::string& employee() const { return employee_; }
    [[nodiscard]] int minutes_on(Day day) const;  // 0 for a day not worked
    [[nodiscard]] int total_minutes() const;      // all seven days added up

private:
    std::string employee_;
    // One total per day, not a list of shifts: every rule today needs only
    // minutes per day. Day::monday is index 0, ..., Day::sunday is index 6
    // (the .cpp turns a Day into its number with static_cast). The `{}`
    // starts all seven totals at 0.
    std::array<int, 7> minutes_by_day_{};
};
// [/snippet:timesheet]
