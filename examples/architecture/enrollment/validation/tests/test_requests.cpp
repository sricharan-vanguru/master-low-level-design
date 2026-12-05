#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "course.hpp"
#include "lld_test.hpp"
#include "requests.hpp"

namespace {

// "field:problem field:problem ...", or "" when the request passed.
template <typename Command>
std::string problems_of(const boundary::Checked<Command>& checked) {
    std::string out;
    if (const auto* problems = std::get_if<std::vector<api::FieldProblem>>(&checked)) {
        for (const api::FieldProblem& p : *problems) {
            out += (out.empty() ? "" : " ") + p.field + ':' + p.problem;
        }
    }
    return out;
}

}  // namespace

// [snippet:boundary-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false. LLD_CHECK_EQ(actual, expected) records a
// failure unless actual == expected, and prints both values when it does.
// They come from the site's small test header, lld_test.hpp.
// problems_of (a helper above) turns a Checked result into one string,
// such as "title:empty capacity:missing", or "" when it holds a command,
// so a whole list of problems can be compared in one line.
// These tests need no service and no stored data: the boundary alone.

// A valid request comes back as a CreateCourse holding the parsed values.
LLD_TEST(a_good_request_becomes_a_command_with_domain_values) {
    const auto checked = boundary::check_create_course("code=CS101&title=Software Design&capacity=30");
    // A pointer to the command if the variant holds one, else nullptr.
    const auto* command = std::get_if<boundary::CreateCourse>(&checked);
    LLD_CHECK(command != nullptr);
    LLD_CHECK_EQ(command->code.text(), std::string{"CS101"});
    LLD_CHECK_EQ(command->title, std::string{"Software Design"});
    LLD_CHECK_EQ(command->capacity, 30);
}

// Five bad requests. Each expected string lists every problem, in the
// order the check finds them: unknown and repeated fields first, then
// each field in turn (code, title, capacity). Proves the boundary does not
// stop at the first mistake, and shows "S01x" (letters after the digits),
// a number too big for an int, and "+7" each being refused.
LLD_TEST(every_problem_is_reported_at_once) {
    LLD_CHECK_EQ(problems_of(boundary::check_create_course("code=cs101&title=&capacity=two&room=B12")),
                 std::string{"room:unknown_field code:bad_format title:empty "
                             "capacity:not_a_whole_number"});
    LLD_CHECK_EQ(problems_of(boundary::check_create_course("code=CS101&code=MA101")),
                 std::string{"code:repeated title:missing capacity:missing"});
    LLD_CHECK_EQ(problems_of(boundary::check_enroll("student=S01x&course=CS101")),
                 std::string{"student:bad_format"});
    LLD_CHECK_EQ(problems_of(boundary::check_create_course("code=CS101&title=T&capacity=99999999999")),
                 std::string{"capacity:out_of_range"});
    LLD_CHECK_EQ(problems_of(boundary::check_create_course("code=CS101&title=T&capacity=+7")),
                 std::string{"capacity:not_a_whole_number"});
}

// A title of exactly 60 characters passes (an empty problem string); 61
// is too long. Proves the limit is inclusive and lives in the boundary.
LLD_TEST(the_title_limit_belongs_to_the_api) {
    // std::string(count, character): 60 copies of 'x'.
    const std::string longest(boundary::max_title_length, 'x');
    LLD_CHECK_EQ(problems_of(boundary::check_create_course("code=CS101&capacity=5&title=" + longest)),
                 std::string{});
    const std::string too_long = longest + 'x';
    LLD_CHECK_EQ(problems_of(boundary::check_create_course("code=CS101&capacity=5&title=" + too_long)),
                 std::string{"title:too_long"});
}

LLD_TEST(the_boundary_and_the_domain_agree_on_capacity) {
    // The rule is written in two places; this test keeps them in step.
    // For capacities -1, 0, 1, and 2 it asks both: does the boundary
    // report no problems, and does the Course constructor not throw? The
    // answers must match each time: no, no, yes, yes.
    for (int capacity = -1; capacity <= 2; ++capacity) {
        const std::string query = "code=CS101&title=T&capacity=" + std::to_string(capacity);
        const bool boundary_accepts = problems_of(boundary::check_create_course(query)).empty();
        bool domain_accepts = true;
        // Building a Course is the domain's check; the course itself is
        // not needed and is destroyed at the end of the try block.
        try {
            const domain::Course course{*domain::CourseCode::parse("CS101"), "T", capacity};
        } catch (const std::invalid_argument&) {
            domain_accepts = false;
        }
        LLD_CHECK(boundary_accepts == domain_accepts);
    }
}
// [/snippet:boundary-tests]
