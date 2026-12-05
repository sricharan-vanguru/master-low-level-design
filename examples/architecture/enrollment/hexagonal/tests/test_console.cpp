#include <string>

#include "console.hpp"
#include "lld_test.hpp"

// [snippet:console-tests]
// The console adapter is tested with a fake core that returns fixed
// results. No rules, storage, or notifications run, so each test
// checks only parsing and reply wording.
namespace {

// A fake core: it implements the whole driving port, but each function
// just returns a fixed answer. enroll also writes down the ids it was
// given, so a test can see what the console passed in. A parameter with
// no name, such as `const std::string&` in add_course, is one the fake
// ignores; leaving the name out says so and avoids an unused warning.
struct FakeUseCases final : core::EnrollmentUseCases {
    // What enroll will answer: waitlisted at position 3, a result that
    // would take at least four enrollments through the real core.
    core::EnrollResult next_enroll{core::EnrollStatus::waitlisted, 3};
    std::string last_student;  // empty until enroll is called
    std::string last_course;

    core::AddCourseResult add_course(const std::string&, int, const std::string&) override {
        return core::AddCourseResult::added;
    }
    core::AddStudentResult add_student(const std::string&, const std::string&) override {
        return core::AddStudentResult::added;
    }
    core::EnrollResult enroll(const std::string& student, const std::string& course) override {
        last_student = student;
        last_course = course;
        return next_enroll;
    }
    // Always "left the seat, and S7 was promoted"; the "S7" text becomes
    // the optional's string.
    core::DropResult drop(const std::string&, const std::string&) override {
        return {core::DropStatus::left_seat, "S7"};
    }
    // Always an empty optional (std::nullopt): "there is no such course".
    std::optional<core::CourseReport> report(const std::string&) const override {
        return std::nullopt;
    }
};

}  // namespace

// LLD_TEST(name) defines one test, LLD_CHECK(condition) fails if the
// condition is false, and LLD_CHECK_EQ(actual, expected) fails, printing
// both, unless they are equal. They come from lld_test.hpp.
//
// The console must split "enroll S1 CS101" into the two ids, pass them
// to the port, and word the fake's answers exactly as a user sees them.
LLD_TEST(the_console_passes_the_words_and_formats_the_result) {
    FakeUseCases fake;
    adapters::Console console{fake};
    LLD_CHECK_EQ(console.run("enroll S1 CS101"),
                 std::string{"ok: S1 waitlisted for CS101 (position 3)"});
    LLD_CHECK_EQ(fake.last_student, std::string{"S1"});
    LLD_CHECK_EQ(fake.last_course, std::string{"CS101"});
    LLD_CHECK_EQ(console.run("drop S1 CS101"),
                 std::string{"ok: S1 dropped CS101; S7 moved from the waitlist"});
}

// "enroll S1" has two words, not three, so the console answers with the
// usage text itself; last_student still being empty proves the fake's
// enroll was never called. "report CS101" is well formed and does reach
// the fake's report, which answers "nothing"; the check shows how the
// console words that answer.
LLD_TEST(the_console_refuses_bad_input_without_calling_the_core) {
    FakeUseCases fake;
    adapters::Console console{fake};
    LLD_CHECK_EQ(console.run("enroll S1"), std::string{"refused: usage: enroll <student> <course>"});
    LLD_CHECK_EQ(console.run("report CS101"), std::string{"refused: no course CS101"});
    LLD_CHECK(fake.last_student.empty());
}
// [/snippet:console-tests]
