#include <string>

#include "console_controller.hpp"
#include "lld_test.hpp"

// [snippet:controller-tests]
// The controller is tested with one fake that implements all five input
// boundaries and records what it was asked.
// LLD_TEST(name) defines one test; LLD_CHECK_EQ(actual, expected) records
// a failure if the two differ. Both come from lld_test.hpp.
namespace {

// One class that derives from all five input boundaries at once, so the
// same object can be passed for every member of UseCaseInputs. Each
// execute takes a different request type, so each one overrides the
// matching base's function. It runs no rules: it counts calls, remembers
// the last course and enroll requests, and returns a fixed answer.
struct FakeUseCases final : use_cases::AddCourseInput,
                            use_cases::AddStudentInput,
                            use_cases::EnrollStudentInput,
                            use_cases::DropStudentInput,
                            use_cases::ReportCourseInput {
    use_cases::AddCourseRequest last_course;
    use_cases::EnrollRequest last_enroll;
    int calls = 0;

    use_cases::AddCourseResponse execute(const use_cases::AddCourseRequest& request) override {
        ++calls;
        last_course = request;
        return {use_cases::AddCourseStatus::added, request.code};
    }
    use_cases::AddStudentResponse execute(const use_cases::AddStudentRequest& request) override {
        ++calls;
        return {use_cases::AddStudentStatus::added, request.id};
    }
    use_cases::EnrollResponse execute(const use_cases::EnrollRequest& request) override {
        ++calls;
        last_enroll = request;
        return {use_cases::EnrollStatus::seated, request.student, request.course, 0};
    }
    use_cases::DropResponse execute(const use_cases::DropRequest& request) override {
        ++calls;
        return {use_cases::DropStatus::not_in_course, request.student, request.course, std::nullopt};
    }
    // This one is const (as ReportCourseInput requires), so it cannot
    // change `calls`; no test here sends a report command.
    use_cases::ReportResponse execute(const use_cases::ReportRequest& request) const override {
        return {request.course, std::nullopt};
    }
};

}  // namespace

// Proves the controller splits the words into the right request fields:
// the capacity text "30" becomes the int 30, the title words are joined
// back into "Software Design", and enroll's two ids land in student and
// course. The reply comes from the real presenter.
LLD_TEST(the_controller_builds_requests_from_the_words) {
    FakeUseCases fake;
    // The same fake fills all five slots, each as a different interface.
    console::ConsoleController controller{{fake, fake, fake, fake, fake}};
    LLD_CHECK_EQ(controller.run("course CS101 30 Software Design"),
                 std::string{"ok: course CS101 added"});
    LLD_CHECK_EQ(fake.last_course.capacity, 30);
    LLD_CHECK_EQ(fake.last_course.title, std::string{"Software Design"});
    // The reply is not checked here, only the request the fake received.
    controller.run("enroll S1 CS101");
    LLD_CHECK_EQ(fake.last_enroll.student, std::string{"S1"});
    LLD_CHECK_EQ(fake.last_enroll.course, std::string{"CS101"});
}

// A capacity that is not a number, a missing word, and an unknown command.
// Proves each gets its refusal text and that calls is still 0 at the end:
// bad syntax never reaches a use case.
LLD_TEST(the_controller_refuses_bad_input_without_calling_a_use_case) {
    FakeUseCases fake;
    console::ConsoleController controller{{fake, fake, fake, fake, fake}};
    LLD_CHECK_EQ(controller.run("course CS101 2x Software Design"),
                 std::string{"refused: capacity must be a whole number of at least 1"});
    LLD_CHECK_EQ(controller.run("enroll S1"),
                 std::string{"refused: usage: enroll <student> <course>"});
    LLD_CHECK_EQ(controller.run("teleport S1"), std::string{"refused: unknown command teleport"});
    LLD_CHECK_EQ(fake.calls, 0);
}
// [/snippet:controller-tests]
