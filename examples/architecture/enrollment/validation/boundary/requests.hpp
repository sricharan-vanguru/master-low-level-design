#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "contract.hpp"
#include "ids.hpp"

namespace boundary {

// [snippet:commands]
// What the boundary hands to the application: requests that have passed
// every check that needs no stored data. The ids are domain values, so
// a command cannot hold a malformed one; the other fields are plain
// values, which anyone can set, so the domain checks them again.
// A checked "create a course" request. code is a domain::CourseCode, so
// it can only hold a well-formed code (parse is the only way to make
// one). title and capacity were checked by the boundary, but nothing in
// the type stops other code from building a CreateCourse with capacity 0,
// which is why the Course constructor checks again.
struct CreateCourse {
    domain::CourseCode code;
    std::string title;
    int capacity = 0;
};

// A checked "enroll" request: both ids are domain values. Whether the
// student and the course exist is not known yet; that needs stored data,
// so the application answers it.
struct Enroll {
    domain::StudentId student;
    domain::CourseCode course;
};

// Either the command, or every problem found in the request.
// std::variant holds exactly one of the types listed, here a Command or a
// list of problems, never both and never neither. The `template` and
// `using` make Checked a short name for any command: Checked<Enroll> is
// std::variant<Enroll, std::vector<api::FieldProblem>>. The caller must
// look at which one it got (handler.cpp does, with std::get_if) before
// using it, so an unchecked request cannot be used by mistake.
template <typename Command>
using Checked = std::variant<Command, std::vector<api::FieldProblem>>;

// The API's own limit, from what the website can show; not a domain rule.
// Counted in bytes: a title with accented letters fits fewer characters.
// `inline constexpr` gives one constant, fixed at compile time, that any
// file including this header can use without a duplicate definition.
inline constexpr std::size_t max_title_length = 60;

// Request text such as "code=CS101&title=Software Design&capacity=30".
// Each runs every check that needs only the text, collects every problem
// instead of stopping at the first, and returns the command only if the
// list stayed empty. Neither throws for a bad request: problems are an
// expected answer, returned as a value.
// check_enroll takes "student=S1&course=CS101".
Checked<CreateCourse> check_create_course(std::string_view query);
Checked<Enroll> check_enroll(std::string_view query);
// [/snippet:commands]

}  // namespace boundary
