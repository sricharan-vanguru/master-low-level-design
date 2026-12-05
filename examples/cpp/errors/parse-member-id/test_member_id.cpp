// CPP-14 tests: every failure reason, the boundaries of the valid range, and
// that both styles agree on every input.
#include "member_id.hpp"

#include <lld_test.hpp>

#include <array>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <variant>

using namespace lld::errors;

namespace {

ParseError error_for(std::string_view text) { return std::get<ParseError>(parse_member_id(text)); }

}  // namespace

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, LLD_CHECK_EQ(actual, expected) records one,
// printing both values, unless they are equal, and
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws that
// type of exception. They come from the site's small test header,
// lld_test.hpp. error_for(text), a helper defined above this snippet,
// returns the ParseError that parse_member_id gives for `text`.
//
// The last two tests: both_styles_agree runs six inputs through the optional
// style and the exception style. For a valid text, member_id_from returns an
// ID equal to the optional's. For an invalid one it throws before the
// comparison inside LLD_CHECK happens, so the catch block runs instead and
// checks that the optional is empty and that the exception carries the same
// reason as parse_member_id. broken_precondition_throws calls the
// constructor with numbers just outside 1..999999: that is a bug in the
// caller, reported as std::out_of_range, not as an InvalidMemberId.

// noexcept(expression) asks the compiler "can this expression throw?"
// without running it; static_assert stops the build if the answer is wrong.
static_assert(noexcept(parse_member_id("M-1")));
static_assert(noexcept(try_parse_member_id("M-1")));
static_assert(!noexcept(member_id_from("M-1")));

// One input or more for every ParseError, including the tricky ones: a
// second minus sign, a plus sign, a trailing space, and an 11-digit number.
LLD_TEST(each_failure_has_its_reason) {
    LLD_CHECK(error_for("") == ParseError::empty);
    LLD_CHECK(error_for("1042") == ParseError::missing_prefix);
    LLD_CHECK(error_for("M-") == ParseError::not_a_number);
    LLD_CHECK(error_for("M--5") == ParseError::not_a_number);
    LLD_CHECK(error_for("M-+5") == ParseError::not_a_number);
    LLD_CHECK(error_for("M-12 ") == ParseError::not_a_number);
    LLD_CHECK(error_for("M-99999999999") == ParseError::out_of_range);  // overflows int
}

// The values just outside (0, 1000000) and just inside (1, 999999) the
// valid range. try_parse_member_id returns an optional, and comparing it
// with a MemberId is true only if it holds an equal ID.
LLD_TEST(range_boundaries) {
    LLD_CHECK(error_for("M-0") == ParseError::out_of_range);
    LLD_CHECK(try_parse_member_id("M-1") == MemberId(1));
    LLD_CHECK(try_parse_member_id("M-999999") == MemberId(999'999));
    LLD_CHECK(error_for("M-1000000") == ParseError::out_of_range);
}

LLD_TEST(both_styles_agree) {
    constexpr std::array<std::string_view, 6> inputs{"M-1", "M-42", "", "X-1", "M-4x", "M-0"};
    for (const std::string_view text : inputs) {
        const std::optional<MemberId> value = try_parse_member_id(text);
        try {
            LLD_CHECK(value == member_id_from(text));
        } catch (const InvalidMemberId& error) {
            LLD_CHECK(!value.has_value());
            LLD_CHECK(error.reason() == std::get<ParseError>(parse_member_id(text)));
        }
    }
}

LLD_TEST(broken_precondition_throws) {
    LLD_CHECK_THROWS(MemberId(0), std::out_of_range);
    LLD_CHECK_THROWS(MemberId(1'000'000), std::out_of_range);
    LLD_CHECK_EQ(MemberId(1042).text(), std::string("M-1042"));
}
// [/snippet:tests]
