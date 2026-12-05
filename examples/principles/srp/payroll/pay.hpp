#pragma once

#include "timesheet.hpp"

// [snippet:pay]
// Finance's rules. Changes when the pay agreement changes.
namespace pay {

// Finance's standard week: 40 hours, 2400 minutes. `inline constexpr` is
// a constant fixed at compile time that can live in a header: every file
// that includes this header shares the one definition.
inline constexpr int standard_week_minutes = 40 * 60;

// Sunday minutes, plus any other minutes beyond the standard week. Reads
// the timesheet through a const reference: no copy, no changes.
[[nodiscard]] int overtime_minutes(const Timesheet& week);

// Regular time at the hourly rate, overtime at 1.5 times; rounded down
// to the cent. Throws std::invalid_argument if hourly_cents < 0. The rate
// is a parameter because it is finance's data, not a fact of the week.
[[nodiscard]] int weekly_pay_cents(const Timesheet& week, int hourly_cents);

}  // namespace pay
// [/snippet:pay]
