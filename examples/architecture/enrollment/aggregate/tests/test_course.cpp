#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "course.hpp"
#include "lld_test.hpp"

namespace {

domain::StudentId student(const char* text) { return *domain::StudentId::parse(text); }
domain::Course course_with_seats(int capacity) {
    return domain::Course{*domain::CourseCode::parse("CS101"), "Software Design", capacity};
}

}  // namespace

// [snippet:course-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) compares with
// == and prints both values if they differ; LLD_CHECK_THROWS(expression,
// type) fails unless the expression throws that type of exception. They
// come from the site's small test header, lld_test.hpp. The helpers
// student("S1") and course_with_seats(n), defined above this region, make
// a StudentId and a CS101 course with n seats. student uses * on the
// optional from parse, which is safe only because the text is known valid.

// Setup: a course with one seat. S1 takes it, S2 waits, S2 asks again.
// Proves: the results, that seating and waitlisting each record one event
// in order, that the refused third call records none, and that
// take_events hands the events over only once.
LLD_TEST(a_full_course_waitlists_and_records_each_change_as_an_event) {
    domain::Course course = course_with_seats(1);
    LLD_CHECK(course.enroll(student("S1")) == domain::JoinResult::seated);
    LLD_CHECK(course.enroll(student("S2")) == domain::JoinResult::waitlisted);
    LLD_CHECK(course.enroll(student("S2")) == domain::JoinResult::already_in_course);

    const std::vector<domain::CourseEvent> events = course.take_events();
    LLD_CHECK_EQ(events.size(), std::size_t{2});  // a refusal records nothing
    // std::holds_alternative<T>(event) is true if the event holds a T now.
    LLD_CHECK(std::holds_alternative<domain::StudentSeated>(events[0]));
    LLD_CHECK(std::holds_alternative<domain::StudentWaitlisted>(events[1]));
    LLD_CHECK(course.take_events().empty());  // taken once
}

// Setup: one seat, S1 seated, S2 waiting; the setup's events are taken
// and thrown away so only the drop's events are left to check.
// Proves: S2 moves into the freed seat, the waitlist empties, and exactly
// one StudentPromoted event names S2.
LLD_TEST(dropping_a_seat_promotes_the_first_in_line) {
    domain::Course course = course_with_seats(1);
    course.enroll(student("S1"));
    course.enroll(student("S2"));
    course.take_events();

    LLD_CHECK(course.drop(student("S1")) == domain::LeaveResult::left_seat);
    LLD_CHECK(course.seated() == std::vector<domain::StudentId>{student("S2")});
    LLD_CHECK(course.waitlist().empty());
    const std::vector<domain::CourseEvent> events = course.take_events();
    LLD_CHECK_EQ(events.size(), std::size_t{1});
    // std::get<T>(event) reads the T inside the variant; it would throw
    // std::bad_variant_access if the event held another type, which would
    // fail the test.
    LLD_CHECK(std::get<domain::StudentPromoted>(events[0]).student == student("S2"));
}

// Proves the constructor's rule: a course with 0 seats cannot be made.

LLD_TEST(a_course_needs_a_seat) { LLD_CHECK_THROWS(course_with_seats(0), std::invalid_argument); }
// [/snippet:course-tests]
