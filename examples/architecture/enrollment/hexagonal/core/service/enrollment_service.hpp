#pragma once

#include "course_store.hpp"
#include "enrollment_use_cases.hpp"
#include "notifier.hpp"
#include "student_register.hpp"

namespace core {

// [snippet:service]
// The use cases. They implement the driving port and use only the
// driven ports, so the core names no adapter: it compiles, and is
// tested, without any storage or delivery code.
//
// `final`: nothing may derive from it. `public EnrollmentUseCases`: it
// is a driving-port implementation, so a Console can be handed one.
class EnrollmentService final : public EnrollmentUseCases {
public:
    // All three must outlive the service. The constructor takes
    // references (so nobody can pass a null) and keeps their addresses
    // (`&courses` is "the address of courses"). The service borrows the
    // adapters; whoever created them, `main` here, still owns them.
    EnrollmentService(CourseStore& courses, StudentRegister& students, Notifier& notifier)
        : courses_{&courses}, students_{&students}, notifier_{&notifier} {}

    // `override` asks the compiler to check that each of these really
    // replaces a virtual function of the driving port.

    AddCourseResult add_course(const std::string& code, int capacity,
                               const std::string& title) override;
    AddStudentResult add_student(const std::string& id, const std::string& name) override;
    EnrollResult enroll(const std::string& student, const std::string& course) override;
    DropResult drop(const std::string& student, const std::string& course) override;
    std::optional<CourseReport> report(const std::string& course) const override;

private:
    // Only port types: the service never names MemoryCourses or any
    // other adapter, so it compiles without them.
    CourseStore* courses_;       // non-owning, never null
    StudentRegister* students_;  // non-owning, never null
    Notifier* notifier_;         // non-owning, never null
};
// [/snippet:service]

}  // namespace core
