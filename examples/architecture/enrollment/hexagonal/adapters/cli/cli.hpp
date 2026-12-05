#pragma once

#include <ostream>
#include <span>
#include <string>

#include "enrollment_use_cases.hpp"

namespace adapters {

// [snippet:cli]
// A second driving adapter, for scripts: runs one command given as
// program arguments, such as {"enroll", "S1", "CS101"}, writes one
// short line to `out`, and returns the exit status. Usage errors go to
// `err`. It uses the same driving port as the console.
//
// The numbers are written out because they are the program's exit
// codes: a `main` would return static_cast<int>(status), and a shell
// script would test for 0, 1, or 2.
enum class ExitStatus { ok = 0, refused = 1, usage = 2 };

// std::span<const std::string> is a view of a run of strings that the
// caller owns, such as a std::vector; nothing is copied, and the
// strings cannot be changed through it. The two streams are borrowed
// for the call, so a test can pass string streams and read them back.
ExitStatus run_cli(core::EnrollmentUseCases& use_cases, std::span<const std::string> args,
                   std::ostream& out, std::ostream& err);
// [/snippet:cli]

}  // namespace adapters
