#include "before.hpp"

#include <algorithm>

namespace before {

int Employee::total_minutes() const {
    int total = 0;
    for (const Shift& shift : shifts_) total += shift.minutes;
    return total;
}

// [snippet:before-impl]
// Version 1 was: return std::max(0, total_minutes() - 40 * 60);
// Then finance agreed that Sunday work is always paid as overtime.
//
// Overtime, as finance now defines it: every Sunday minute, plus any
// weekday or Saturday minutes beyond 40 hours (40 * 60 = 2400 minutes).
int Employee::overtime_minutes() const {
    // Add up the Sunday minutes only.
    int sunday = 0;
    for (const Shift& shift : shifts_) {
        if (shift.day == Day::sunday) sunday += shift.minutes;
    }
    // total - sunday is the non-Sunday time; anything over 2400 of it is
    // overtime too. std::max(0, ...) stops a short week counting as
    // negative overtime. For Cy (240 Mon, 480 Sat, 480 Sun, 1200 in all):
    // 480 + max(0, 1200 - 480 - 2400) = 480 + 0 = 480.
    return sunday + std::max(0, total_minutes() - sunday - 40 * 60);
}

// Regular minutes at the hourly rate, overtime minutes at 1.5 times it.
// One minute of regular time is hourly / 60 cents, which is hourly * 2 /
// 120; one minute of overtime is hourly * 1.5 / 60, which is hourly * 3 /
// 120. Writing both over 120 keeps the sum in whole numbers until the one
// division at the end, which rounds down to a whole cent. The minutes are
// held as long long (a wider integer) so the multiplications cannot
// overflow an int for a large rate; static_cast<int> turns the result back.
int Employee::pay_cents() const {
    const long long overtime = overtime_minutes();
    const long long regular = total_minutes() - overtime;
    return static_cast<int>((regular * hourly_cents_ * 2 + overtime * hourly_cents_ * 3) / 120);
}

// Operations' question, "more than 40 hours?", answered by calling
// finance's helper. That was right while overtime meant only "beyond 40
// hours". Since the Sunday rule, any Sunday work makes this true: Cy's
// 20-hour week has 480 overtime minutes, so Cy is reported as overworked.
bool Employee::overworked() const { return overtime_minutes() > 0; }
// [/snippet:before-impl]

std::string Employee::payroll_line() const { return name_ + ";" + std::to_string(pay_cents()); }

}  // namespace before
