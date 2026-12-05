#include <string>

#include "console_presenter.hpp"
#include "lld_test.hpp"

// [snippet:presenter-tests]
// The presenter is tested with hand-made response models. No use case,
// gateway, or entity exists in this test program.
// LLD_TEST(name) defines one test; LLD_CHECK_EQ(actual, expected) records
// a failure if the two differ. Both come from lld_test.hpp.

// Two responses built by hand, in member order {status, student, course,
// position}. Proves the waitlisted reply shows the position and the
// unknown-student reply names the student.
LLD_TEST(the_presenter_words_each_enroll_response) {
    using use_cases::EnrollStatus;
    const use_cases::EnrollResponse waitlisted{EnrollStatus::waitlisted, "S1", "CS101", 3};
    LLD_CHECK_EQ(console::present(waitlisted),
                 std::string{"ok: S1 waitlisted for CS101 (position 3)"});
    const use_cases::EnrollResponse unknown{EnrollStatus::no_such_student, "S9", "CS101", 0};
    LLD_CHECK_EQ(console::present(unknown), std::string{"refused: no student S9"});
}

// A report for a two-seat course with one seated student and an empty
// waitlist. Proves the three-line layout: the seat count "1/2", the seated
// names, and "(none)" for an empty list. The nested braces fill
// ReportResponse {course, report}, CourseReport {title, capacity, seated,
// waitlist}, and one StudentLine {id, name}; the final {} is the empty
// waitlist. The adjacent string literals below join into one string.
LLD_TEST(the_presenter_lays_out_a_report) {
    const use_cases::ReportResponse response{
        "CS101", use_cases::CourseReport{"Software Design", 2, {{"S2", "Grace Hopper"}}, {}}};
    LLD_CHECK_EQ(console::present(response),
                 std::string{"ok: CS101 Software Design, 1/2 seats taken\n"
                             "  seated: S2 Grace Hopper\n"
                             "  waitlist: (none)"});
}
// [/snippet:presenter-tests]
