#include <set>

#include "course.hpp"
#include "lld_test.hpp"
#include "registrar.hpp"
#include "student_load.hpp"

namespace {

domain::CourseCode code(const char* text) { return *domain::CourseCode::parse(text); }

}  // namespace

// [snippet:registrar-tests]
// LLD_TEST, LLD_CHECK and LLD_CHECK_EQ come from lld_test.hpp, as in the
// course tests. code("CS101"), defined above this region, makes a
// CourseCode from text known to be valid.

// Setup: S3's empty load and four courses; CS101 has one seat, already
// given to S1. S3 joins CS101 (waitlisted), MA101 and PH101 (seated).
// Proves: the waitlist place counts, so EN101 is refused as a fourth
// course, and the refusal leaves both aggregates alone: the load still
// has 3 courses and EN101 has no S3 anywhere.
LLD_TEST(the_limit_counts_waitlists_and_refusal_changes_neither_aggregate) {
    domain::StudentLoad load{*domain::StudentId::parse("S3")};
    domain::Course full{code("CS101"), "Software Design", 1};
    domain::Course algebra{code("MA101"), "Linear Algebra", 30};
    domain::Course physics{code("PH101"), "Physics", 30};
    domain::Course writing{code("EN101"), "Technical Writing", 30};
    full.enroll(*domain::StudentId::parse("S1"));

    LLD_CHECK(domain::enroll(load, full).status == domain::EnrollStatus::waitlisted);
    LLD_CHECK(domain::enroll(load, algebra).status == domain::EnrollStatus::seated);
    LLD_CHECK(domain::enroll(load, physics).status == domain::EnrollStatus::seated);

    LLD_CHECK(domain::enroll(load, writing).status == domain::EnrollStatus::at_course_limit);
    LLD_CHECK_EQ(load.courses().size(), domain::StudentLoad::max_courses);
    LLD_CHECK(writing.seated().empty());
    LLD_CHECK(!writing.contains(*domain::StudentId::parse("S3")));
}

// Setup: S3 seated in PH101. Proves: dropping returns left_seat and also
// empties the load, and a second drop is refused as not_in_course.
LLD_TEST(dropping_frees_a_place_in_the_load) {
    domain::StudentLoad load{*domain::StudentId::parse("S3")};
    domain::Course physics{code("PH101"), "Physics", 30};
    domain::enroll(load, physics);

    LLD_CHECK(domain::drop(load, physics) == domain::LeaveResult::left_seat);
    LLD_CHECK(load.courses().empty());
    LLD_CHECK(domain::drop(load, physics) == domain::LeaveResult::not_in_course);
}
// [/snippet:registrar-tests]
