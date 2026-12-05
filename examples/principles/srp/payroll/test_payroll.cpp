#include <stdexcept>
#include <string>
#include <vector>

#include "bank_export.hpp"
#include "before.hpp"
#include "lld_test.hpp"
#include "pay.hpp"
#include "timesheet.hpp"
#include "workload.hpp"

namespace {
Timesheet weekend_worker() {  // 4 h Monday, 8 h Saturday, 8 h Sunday: 20 h
    Timesheet week{"Cy"};
    week.add_shift(Day::monday, 240);
    week.add_shift(Day::saturday, 480);
    week.add_shift(Day::sunday, 480);
    return week;
}
}  // namespace

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from the
// site's small test header, lld_test.hpp.
//
// weekend_worker() is a helper defined above (not shown). It returns Cy's
// week as a Timesheet: 4 h Monday, 8 h Saturday, 8 h Sunday, 20 h in all.

// The bug, pinned: finance's Sunday rule changed operations' report. Cy
// works only 20 hours, yet the old class says "overworked", because 8 of
// those hours are on Sunday.
LLD_TEST(before_calls_a_twenty_hour_week_overworked) {
    before::Employee cy{"Cy", 1800};
    cy.add_shift(Day::monday, 240);
    cy.add_shift(Day::saturday, 480);
    cy.add_shift(Day::sunday, 480);
    LLD_CHECK(cy.overworked());
}

// The fix: the same week is overtime for finance (all 480 Sunday minutes)
// but well under operations' limit (1200 minutes is not over 2400).
LLD_TEST(sunday_is_overtime_for_pay_but_not_for_workload) {
    const Timesheet week = weekend_worker();
    LLD_CHECK(pay::overtime_minutes(week) == 480);
    LLD_CHECK(pay::weekly_pay_cents(week, 1800) == 43200);  // 12 h x 18.00 + 8 h x 27.00
    LLD_CHECK(!workload::over_limit(week));
}

// Ben: five 9-hour weekdays, 2700 minutes, so 300 beyond 2400. Pay is
// 2400 min x 20.00 an hour = 800.00, plus 300 min x 30.00 an hour =
// 150.00, so 95000 cents. Both groups agree Ben is over 40 hours.
LLD_TEST(minutes_beyond_forty_hours_are_overtime) {
    Timesheet week{"Ben"};
    // A brace list of Days: the loop runs once for each of the five.
    for (const Day day : {Day::monday, Day::tuesday, Day::wednesday, Day::thursday, Day::friday}) {
        week.add_shift(day, 540);
    }
    LLD_CHECK(pay::overtime_minutes(week) == 300);
    LLD_CHECK(pay::weekly_pay_cents(week, 2000) == 95000);
    LLD_CHECK(workload::over_limit(week));
}

// The edge of the limit: five 8-hour days are exactly 2400 minutes. The
// limit is "more than 40 hours", so this is not over it, and no overtime.
LLD_TEST(exactly_forty_hours_is_not_over_the_limit) {
    Timesheet week{"Ana"};
    for (const Day day : {Day::monday, Day::tuesday, Day::wednesday, Day::thursday, Day::friday}) {
        week.add_shift(day, 480);
    }
    LLD_CHECK(!workload::over_limit(week));
    LLD_CHECK(pay::overtime_minutes(week) == 0);
}

// The split moved code without changing finance's results: the old class
// and the new pay function give Cy the same pay (43200 cents).
LLD_TEST(pay_is_unchanged_by_the_split) {
    before::Employee cy{"Cy", 1800};
    cy.add_shift(Day::monday, 240);
    cy.add_shift(Day::saturday, 480);
    cy.add_shift(Day::sunday, 480);
    LLD_CHECK(cy.pay_cents() == pay::weekly_pay_cents(weekend_worker(), 1800));
}

// A negative rate makes no sense, so pay throws rather than return one.
LLD_TEST(pay_refuses_a_negative_rate) {
    LLD_CHECK_THROWS(pay::weekly_pay_cents(weekend_worker(), -1), std::invalid_argument);
}

// The timesheet's invariant: 20 h on Monday is fine, but 5 h more would
// make 25 h in one day; a 0-minute shift and an empty name are refused
// too. The last check proves the refused shift changed nothing.
LLD_TEST(timesheets_refuse_impossible_shifts) {
    Timesheet week{"Ana"};
    week.add_shift(Day::monday, 20 * 60);
    LLD_CHECK_THROWS(week.add_shift(Day::monday, 5 * 60), std::invalid_argument);  // 25 h
    LLD_CHECK_THROWS(week.add_shift(Day::tuesday, 0), std::invalid_argument);
    LLD_CHECK_THROWS(Timesheet{""}, std::invalid_argument);
    LLD_CHECK(week.minutes_on(Day::monday) == 20 * 60);  // the refused shift left no trace
}

// One good line, then the two things the format cannot hold. line() is
// [[nodiscard]], so (void) says "result ignored on purpose" (the macro
// also discards it itself).
LLD_TEST(the_bank_format_refuses_what_it_cannot_hold) {
    LLD_CHECK(bank_export::line("Ana", 80000) == "Ana;80000");
    LLD_CHECK_THROWS((void)bank_export::line("Smith; Jo", 100), std::invalid_argument);
    LLD_CHECK_THROWS((void)bank_export::line("Ana", -1), std::invalid_argument);
}
// [/snippet:tests]
