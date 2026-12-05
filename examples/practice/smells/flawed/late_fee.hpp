#pragma once

// FLAWED EXAMPLE (PRC-06, snippet 1): an exercise. Compiled to show that it
// builds without warnings; never run as a test. The problem is named on the
// page, in the hidden answer. Reworked in practice/smells/fixed/late_fee.hpp.

namespace prc_smell_flawed {

// [snippet:flawed]
// FLAWED (exercise: find the problem; do not copy).
// The fee for a library book returned late, in pounds. Both days are whole
// days counted from the day the library opened. fee_per_day and max_fee are
// in pounds too.
inline double late_fee(int due_day, int returned_day, double fee_per_day, double max_fee) {
    if (returned_day <= due_day) {
        return 0.0;  // on time or early: no fee
    }
    // An int times a double gives a double: days late times the daily fee.
    const double fee = (returned_day - due_day) * fee_per_day;
    return fee < max_fee ? fee : max_fee;  // never more than the cap
}

// Two callers, in two other files. Both compile without a warning.
inline double fee_at_desk(int due_day, int today) {
    return late_fee(due_day, today, 0.25, 5.00);
}

inline double fee_at_kiosk(int due_day, int today) {
    return late_fee(today, due_day, 5.00, 0.25);
}
// [/snippet:flawed]

}  // namespace prc_smell_flawed
