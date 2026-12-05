#pragma once

#include <string>
#include <string_view>

#include "input_boundaries.hpp"

namespace console {

// [snippet:controller]
// The input boundaries the console can call. References, because none
// may be missing; every one must outlive the controller.
// Each member names an interface, not an interactor class, so the console
// never sees how a use case is carried out. `report` is a const reference
// because ReportCourseInput::execute is const: reporting changes nothing.
struct UseCaseInputs {
    use_cases::AddCourseInput& add_course;
    use_cases::AddStudentInput& add_student;
    use_cases::EnrollStudentInput& enroll;
    use_cases::DropStudentInput& drop;
    const use_cases::ReportCourseInput& report;
};

// The console's controller: turns a command line into a request model,
// calls one input boundary, and hands the response to the presenter.
// It refuses only bad syntax; it never applies a rule such as "no free
// seat" (the use case's job) and never words a result (the presenter's).
class ConsoleController {
public:
    // `explicit` stops a UseCaseInputs from turning into a controller
    // by accident. Copying the struct copies the five references, not the
    // objects they refer to.
    explicit ConsoleController(const UseCaseInputs& inputs) : inputs_{inputs} {}

    // Runs one command line and returns the reply, "ok: ..." or "refused: ...".
    // std::string_view is a read-only view of text the caller owns; run
    // does not keep it after it returns.
    std::string run(std::string_view line);

private:
    UseCaseInputs inputs_;  // a copy of the references: non-owning
};
// [/snippet:controller]

}  // namespace console
