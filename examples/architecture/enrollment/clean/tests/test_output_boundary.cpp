#include <string>
#include <string_view>

#include "enroll_student.hpp"
#include "lld_test.hpp"
#include "memory_gateways.hpp"
#include "presenting_enroll.hpp"

// [snippet:output-boundary-tests]
// The push form gives the same text as the returning form; the
// presenter object holds it until a view reads it.
// LLD_TEST(name) defines one test, and LLD_CHECK_EQ(actual, expected)
// records a failure if the two values are not equal. Both come from the
// site's small test header, lld_test.hpp.
// namespace { ... } with no name keeps the helper private to this file.
namespace {

// A notifier that ignores every message: this test is about the reply
// text, not about notifications. The parameters have no names because
// the body does not use them.
struct SilentNotifier final : use_cases::Notifier {
    void notify(const entities::StudentId&, std::string_view) override {}
};

}  // namespace

// Sets up one course with one seat and one student, wires the real enroll
// interactor into the push form, and enrolls the same student twice.
// Proves the presenter object receives each response and holds its text:
// first the seated reply, then (after the second call overwrites it) the
// "already enrolled" refusal.
LLD_TEST(the_presenter_object_receives_the_response) {
    adapters::MemoryCourses courses;
    adapters::MemoryStudents students;
    SilentNotifier notifier;
    // add returns a bool (false if the code or id is taken); these tests
    // start from empty stores, so the result is not checked.
    courses.add(entities::Course{"CS101", "Software Design", 1});
    students.add(entities::Student{"S1", "Ada Lovelace"});
    use_cases::EnrollStudent enroll{students, courses, notifier};

    variants::ConsoleEnrollPresenter presenter;
    // pushing borrows enroll and presenter; both live until the test ends.
    variants::PresentingEnrollStudent pushing{enroll, presenter};
    // {"S1", "CS101"} builds the EnrollRequest {student, course}.
    pushing.execute({"S1", "CS101"});
    LLD_CHECK_EQ(presenter.view_model(), std::string{"ok: S1 enrolled in CS101"});
    pushing.execute({"S1", "CS101"});
    LLD_CHECK_EQ(presenter.view_model(), std::string{"refused: S1 is already enrolled in CS101"});
}
// [/snippet:output-boundary-tests]
