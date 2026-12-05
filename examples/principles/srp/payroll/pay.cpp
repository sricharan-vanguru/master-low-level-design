#include "pay.hpp"

#include <algorithm>
#include <stdexcept>

namespace pay {

// [snippet:pay-impl]
// The same rule as the old helper, now owned by finance alone. Every
// Sunday minute counts, plus the non-Sunday minutes beyond 2400;
// std::max(0, ...) keeps a short week from giving negative overtime.
int overtime_minutes(const Timesheet& week) {
    const int sunday = week.minutes_on(Day::sunday);
    return sunday + std::max(0, week.total_minutes() - sunday - standard_week_minutes);
}

// Refuse a negative rate first, then split the week into overtime and
// regular minutes, and price both over a common 120 (see the walkthrough
// below the code): regular is rate * 2 / 120 a minute, overtime rate * 3 /
// 120. long long is a wider integer, so the products cannot overflow an
// int; the single division at the end rounds down to a whole cent.
int weekly_pay_cents(const Timesheet& week, int hourly_cents) {
    if (hourly_cents < 0) throw std::invalid_argument("hourly rate cannot be negative");
    const long long overtime = overtime_minutes(week);
    const long long regular = week.total_minutes() - overtime;
    return static_cast<int>((regular * hourly_cents * 2 + overtime * hourly_cents * 3) / 120);
}
// [/snippet:pay-impl]

}  // namespace pay
