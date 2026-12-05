#pragma once

#include <string>
#include <vector>

#include "timesheet.hpp"

// [snippet:workload]
// Operations' rule. Changes when the health-and-safety policy changes.
namespace workload {

// The same number as pay::standard_week_minutes today, but a different
// decision by different people, so it is not shared (see DRY).
inline constexpr int limit_minutes = 40 * 60;

// True if the week's total, whatever the days, is more than the limit.
// `>` rather than `>=`: exactly 40 hours is not over. Sunday minutes count
// like any others here, because this rule is about time worked, not pay.
// `inline` lets a function body sit in a header that many files include.
[[nodiscard]] inline bool over_limit(const Timesheet& week) {
    return week.total_minutes() > limit_minutes;
}

// Names of everyone over the limit, in the order given. Returns a new
// vector of copies of the names; the timesheets are only read.
[[nodiscard]] std::vector<std::string> overworked(const std::vector<Timesheet>& weeks);

}  // namespace workload
// [/snippet:workload]
