// MOD-04 tests: each relationship behaves as its kind promises.
#include "course.hpp"
#include "department.hpp"

#include <lld_test.hpp>

#include <memory>
#include <sstream>
#include <stdexcept>
#include <type_traits>

using namespace lld::relationships;

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK_EQ(actual, expected) records a
// failure unless the two are equal, and prints both.
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws that
// type of exception. They come from the site's small test header,
// lld_test.hpp.

// Composition through unique_ptr: a course cannot be copied, but it can be
// moved.
// static_assert is checked by the compiler, not when the tests run: if the
// condition is false, this file does not compile. The std::is_..._v traits
// ask "can a Course be copied?" and "can it be moved without throwing?".
static_assert(!std::is_copy_constructible_v<Course>);
static_assert(std::is_nothrow_move_constructible_v<Course>);

// Inheritance: an Exam worth 70% and a Project worth 30% go into one course,
// which only sees them as Assessments. The total of 100 proves each virtual
// weight_percent call reached the right class, and the second description
// proves Project's own describe() ran.
LLD_TEST(assessments_are_used_through_the_base_class) {
    const Instructor lead{"Lead"};
    Course course{"C1", "Course", lead};
    course.add_assessment(std::make_unique<Exam>(60, 70));
    course.add_assessment(std::make_unique<Project>(5, 30));
    LLD_CHECK_EQ(course.total_weight_percent(), 100);
    const auto descriptions = course.assessment_descriptions();
    // .at(1) is the second element (counting from 0), with a bounds check.
    LLD_CHECK_EQ(descriptions.at(1), std::string{"project (due week 5, 30%)"});
}

// The course refuses an empty unique_ptr: nullptr converts to one.
LLD_TEST(a_course_refuses_a_null_assessment) {
    const Instructor lead{"Lead"};
    Course course{"C1", "Course", lead};
    LLD_CHECK_THROWS(course.add_assessment(nullptr), std::invalid_argument);
}

// Association: re-pointing the course at a second instructor changes which
// one it reports, and leaves the first instructor existing and unchanged.
LLD_TEST(changing_the_lead_changes_only_the_association) {
    const Instructor first{"First"};
    const Instructor second{"Second"};
    Course course{"C1", "Course", first};
    course.change_lead(second);
    LLD_CHECK_EQ(course.lead().name(), std::string{"Second"});
    LLD_CHECK_EQ(first.name(), std::string{"First"});  // still exists, unchanged
}

// Aggregation: one course is listed by two departments at once, which only
// works because neither department owns it. The timetable is written into
// a std::ostringstream (a stream that collects text in memory), so the
// test can compare it, character for character, with the expected text.
LLD_TEST(a_department_shows_courses_it_does_not_own) {
    const Instructor lead{"Lead"};
    Course course{"C1", "Course", lead};
    course.add_session({"Fri", 10, "A1"});
    Department first{"First"};
    Department second{"Second"};
    first.list(course);
    second.list(course);  // one course, two departments
    std::ostringstream out;
    second.print_timetable(out);
    LLD_CHECK_EQ(out.str(), std::string{"Second timetable\n  Fri 10:00 C1 in A1 (Lead)\n"});
    LLD_CHECK_EQ(first.course_count(), std::size_t{1});
}
// [/snippet:tests]
