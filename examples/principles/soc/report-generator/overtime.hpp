#pragma once

#include <span>
#include <string>
#include <vector>

#include "timesheet.hpp"

// [snippet:overtime]
// The rule: what counts as overtime. No input, no output, no text.
// 40 hours as minutes. `inline constexpr`: a compile-time constant that
// can be defined in a header shared by many files.
inline constexpr int regular_minutes_per_week = 40 * 60;

// One person's week, worked out: total time and the overtime part of it.
struct WeekTotal {
    std::string person;
    int week = 0;
    int worked_minutes = 0;
    int overtime_minutes = 0;
};

// One total per person and week, ordered by person, then week.
// std::span<const Entry> is a read-only view of entries stored in a row
// somewhere else (a std::vector converts to it), so nothing is copied and
// the function does not care which container holds them.
[[nodiscard]] std::vector<WeekTotal> weekly_totals(std::span<const Entry> entries);
// [/snippet:overtime]
