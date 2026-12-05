#pragma once

#include <string>
#include <utility>
#include <vector>

#include "day.hpp"

// [snippet:before]
// Before: one class serves three groups of people. Finance owns the pay
// rules, operations owns the workload check, and the bank owns the file
// format. All three live here, and two share a helper.
namespace before {

// One stretch of work: which day, and how many minutes. Day is an enum
// class of the seven weekdays, monday to sunday (day.hpp).
struct Shift {
    Day day;
    int minutes;
};

// An employee's week, plus every rule anyone has about it. Nothing here
// checks its input: a negative rate or a 30-hour day is accepted.
class Employee {
public:
    // The name is taken by value and moved into name_, so a caller's
    // string is copied once at most (see the idiom reference on std::move).
    Employee(std::string name, int hourly_cents)
        : name_{std::move(name)}, hourly_cents_{hourly_cents} {}
    // {day, minutes} builds a Shift from its two fields, in order, and
    // push_back appends it to the list of shifts.
    void add_shift(Day day, int minutes) { shifts_.push_back({day, minutes}); }

    [[nodiscard]] int pay_cents() const;            // finance
    [[nodiscard]] bool overworked() const;          // operations: more than 40 hours?
    [[nodiscard]] std::string payroll_line() const; // the bank's import format

private:
    [[nodiscard]] int total_minutes() const;        // all shifts added up
    // Shared by pay and overworked: one helper, two groups' rules. This
    // private line is where the bug below comes from.
    [[nodiscard]] int overtime_minutes() const;

    std::string name_;
    int hourly_cents_;
    std::vector<Shift> shifts_;
};

}  // namespace before
// [/snippet:before]
