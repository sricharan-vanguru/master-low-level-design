#pragma once

#include <string>
#include <string_view>

#include "models.hpp"

namespace console {

// [snippet:presenter]
// The console's presenter: turns each response model into the reply
// text, which is the console's whole view model. It keeps no state, so
// it is a set of functions rather than a class.
// All five share the name `present`; they are overloads, and the compiler
// picks the one whose parameter type matches the response passed in. That
// is why the controller can write present(...execute(...)) for every
// command without naming a different function each time.
std::string present(const use_cases::AddCourseResponse& response);
std::string present(const use_cases::AddStudentResponse& response);
std::string present(const use_cases::EnrollResponse& response);
std::string present(const use_cases::DropResponse& response);
std::string present(const use_cases::ReportResponse& response);

// Replies for input the controller could not turn into a request.
// They live here, with the other wording, so the presenter writes every
// reply; only the usage text, such as "report <course>", comes from the
// controller. The controller calls them; no use case is involved.
std::string refuse_empty();
std::string refuse_unknown(std::string_view command);
std::string refuse_usage(std::string_view usage);
std::string refuse_bad_capacity();
// [/snippet:presenter]

}  // namespace console
