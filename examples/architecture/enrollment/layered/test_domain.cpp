#include <stdexcept>
#include <string>

#include "course.hpp"
#include "lld_test.hpp"

// [snippet:domain-tests]
// The domain is tested on its own: no store, no outbox, no text.
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) records one
// if the two are not equal (==) and prints both; LLD_CHECK_THROWS(expression,
// type) fails unless the expression throws that type of exception. They
// come from the site's small test header, lld_test.hpp.
// The `using` lines let the tests write Course instead of domain::Course.
using domain::Course;
using domain::DropOutcome;
using domain::EnrollOutcome;

// One seat: S1 takes it, then S2 and S3 queue. Proves the outcome kinds
// and that waitlist positions count from 1 in arrival order. The expected
// values are written std::size_t{1} so both sides of the comparison have
// the same unsigned type as `position`.
LLD_TEST(a_full_course_waitlists_in_arrival_order) {
    Course course{"CS101", "Software Design", 1};
    LLD_CHECK(course.enroll("S1").kind == EnrollOutcome::Kind::seated);
    const EnrollOutcome second = course.enroll("S2");
    LLD_CHECK(second.kind == EnrollOutcome::Kind::waitlisted);
    LLD_CHECK_EQ(second.position, std::size_t{1});
    LLD_CHECK_EQ(course.enroll("S3").position, std::size_t{2});
}

// S1 is seated and S2 waits; each then tries again. Proves both repeats
// are refused with their own kind and that neither list grew.
LLD_TEST(nobody_is_listed_twice) {
    Course course{"CS101", "Software Design", 1};
    course.enroll("S1");  // setup; the outcome is not needed here
    course.enroll("S2");
    LLD_CHECK(course.enroll("S1").kind == EnrollOutcome::Kind::already_seated);
    LLD_CHECK(course.enroll("S2").kind == EnrollOutcome::Kind::already_waitlisted);
    LLD_CHECK_EQ(course.seated().size(), std::size_t{1});
    LLD_CHECK_EQ(course.waitlist().size(), std::size_t{1});
}

// S1 seated, S2 then S3 waiting. Dropping S1 must promote S2 (the first in
// line, not S3); dropping S3 just removes them from the waitlist; and
// dropping S9, who was never in the course, is reported as not_in_course.
LLD_TEST(a_freed_seat_goes_to_the_first_student_waiting) {
    Course course{"CS101", "Software Design", 1};
    course.enroll("S1");
    course.enroll("S2");
    course.enroll("S3");
    const DropOutcome dropped = course.drop("S1");
    LLD_CHECK(dropped.kind == DropOutcome::Kind::left_seat);
    LLD_CHECK(dropped.promoted == std::optional<std::string>{"S2"});
    LLD_CHECK(course.drop("S3").kind == DropOutcome::Kind::left_waitlist);
    LLD_CHECK(course.drop("S9").kind == DropOutcome::Kind::not_in_course);
    LLD_CHECK(course.waitlist().empty());
}

// A capacity of 0 must throw. The extra parentheses around Course{...} are
// needed because a macro splits its arguments at commas, and braces do not
// protect the commas inside them; parentheses do.
LLD_TEST(a_course_needs_at_least_one_seat) {
    LLD_CHECK_THROWS((Course{"CS101", "Software Design", 0}), std::invalid_argument);
}
// [/snippet:domain-tests]
