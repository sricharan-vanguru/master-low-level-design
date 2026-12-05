#include <string>

#include "anemic_course.hpp"
#include "course.hpp"
#include "lld_test.hpp"

// [snippet:anemic-tests]
// Two one-seat sections, `a` (CS101-A) and `b` (CS101-B). S1 takes the seat
// in `a`, and S2 the seat in `b`. Then S1 is moved from `a` to `b`. The
// check proves the flaw: `b` now has two seated students and a capacity of
// 1. The test passes because the bug is real.
LLD_TEST(the_anemic_model_lets_a_later_use_case_break_the_capacity_rule) {
    anemic::CourseRecord a{"CS101-A", "Software Design", 1, {}, {}};
    anemic::CourseRecord b{"CS101-B", "Software Design", 1, {}, {}};
    anemic::enroll(a, "S1");
    anemic::enroll(b, "S2");
    anemic::move_to_section(a, b, "S1");
    LLD_CHECK_EQ(b.seated.size(), std::size_t{2});  // two students in one seat
}

// The same situation with domain::Course: the one seat in `b` is taken by S2.
// Course has no public list to push into, so the only way to add S1 is
// enroll, which puts S1 on the waitlist and leaves one student seated.
LLD_TEST(the_domain_course_offers_no_way_to_do_that) {
    domain::Course b{"CS101-B", "Software Design", 1};
    b.enroll("S2");
    // A move can only use the course's own operations, so the rule holds.
    LLD_CHECK(b.enroll("S1").kind == domain::EnrollOutcome::Kind::waitlisted);
    LLD_CHECK_EQ(b.seated().size(), std::size_t{1});
}
// [/snippet:anemic-tests]
