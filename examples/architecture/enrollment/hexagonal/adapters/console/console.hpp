#pragma once

#include <string>
#include <string_view>

#include "enrollment_use_cases.hpp"

namespace adapters {

// [snippet:console]
// A driving adapter: the registrar's console. It turns a command line
// into one call on the driving port, and the result into a reply. It
// sees only the port, so it can be tested with a fake core.
//
// Its only include from the core is enrollment_use_cases.hpp, the
// driving port, so it cannot name a Course, a store, or the service.
class Console {
public:
    // `use_cases` must outlive the console. The console borrows it and
    // keeps its address. `explicit` stops a stray conversion from
    // turning a use-cases object into a Console without anyone asking.
    explicit Console(core::EnrollmentUseCases& use_cases) : use_cases_{&use_cases} {}

    // Runs one command line and returns the reply, "ok: ..." or "refused: ...".
    // The line is split into words; the first word picks one call on the
    // port (course, student, enroll, drop, or report), and that call's
    // result is turned into text. A line with the wrong number of words,
    // or an unknown command, is refused here, without calling the core.
    std::string run(std::string_view line);

private:
    core::EnrollmentUseCases* use_cases_;  // non-owning, never null
};
// [/snippet:console]

}  // namespace adapters
