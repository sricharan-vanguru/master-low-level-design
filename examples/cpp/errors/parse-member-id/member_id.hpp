// CPP-14 example: parsing a member ID such as "M-1042", with the failure
// contract written two ways: exceptions, and error values.
//
// Ownership: MemberId is a small value type. The parse functions read the
// caller's text only during the call and keep nothing.
// Thread safety: all functions are pure; safe to call from any thread.
#pragma once

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>

namespace lld::errors {

// [snippet:member-id]
// A library member's ID, such as M-1042. It is a small value: copy it freely.
// Invariant: 1 <= number() <= 999999. The constructor is the only way to
// make one from a number, and it refuses any other number, so every MemberId
// that exists is valid and no function that receives one has to check again.
// The `= default` operator== below asks the compiler to write ==: two IDs
// are equal when their numbers are equal. `friend` lets it be written inside
// the class and still be called as a plain a == b.
class MemberId {
public:
    // The largest allowed number, shared by the class and its users (static)
    // and fixed at compile time (constexpr). The ' is only a digit separator,
    // like a comma in 999,999; the value is 999999.
    static constexpr int max_number = 999'999;

    // Precondition: 1 <= number <= max_number. Breaking it is a bug in the
    // caller, so it throws std::out_of_range rather than returning an error.
    explicit MemberId(int number);

    [[nodiscard]] int number() const noexcept { return number_; }
    [[nodiscard]] std::string text() const;  // "M-" followed by the number
    friend bool operator==(const MemberId&, const MemberId&) = default;

private:
    int number_;
};
// [/snippet:member-id]

// [snippet:errors]
// Every way that text can fail to be a member ID, with examples:
//   empty           ""
//   missing_prefix  does not start with "M-": "1042", "m-1042"
//   not_a_number    nothing, a sign, or junk after "M-": "M-", "M--5", "M-12x"
//   out_of_range    a number, but not 1 to 999999: "M-0", "M-1000000"
// `enum class` names a fixed set of values. Unlike a plain enum, each name is
// written with the type in front (ParseError::empty), and it does not turn
// into an int by itself, so a reason cannot be mixed up with a number.
enum class ParseError { empty, missing_prefix, not_a_number, out_of_range };

// A short English sentence for a reason, such as "the text is empty", for
// messages shown to people. The string_view looks at a string literal, which
// lives for the whole program, so it never dangles. noexcept: it only picks
// one of a few fixed texts, so it cannot fail.
[[nodiscard]] std::string_view describe(ParseError error) noexcept;
// [/snippet:errors]

// [snippet:values]
// Error-value style. Neither function throws: failure is a normal result
// that the caller must look at.

// Either a MemberId or the reason the text is not one.
// std::variant<MemberId, ParseError> always holds exactly one of the two
// and remembers which. The caller asks which (for example with
// std::get_if) before using the value.
using ParseResult = std::variant<MemberId, ParseError>;
// Reads text such as "M-1042": a MemberId if the text is valid, otherwise
// the first problem found. It reads `text` only during the call.
// [[nodiscard]]: the compiler warns if a caller ignores the result.
// noexcept: every failure is returned as a value, never thrown.
[[nodiscard]] ParseResult parse_member_id(std::string_view text) noexcept;

// When the caller only needs to know whether it worked.
// Returns the MemberId, or an empty optional (std::nullopt) if the text is
// not valid; the reason is dropped. It calls parse_member_id, so the two
// always agree about which texts are valid.
[[nodiscard]] std::optional<MemberId> try_parse_member_id(std::string_view text) noexcept;
// [/snippet:values]

// [snippet:exceptions]
// Exception style. Thrown by member_id_from(); carries the reason.
// It derives from the standard std::invalid_argument, so a handler that
// catches std::invalid_argument or std::exception catches it too, and
// what() gives a whole message, such as:
//   invalid member ID "M-0": the number is not between 1 and 999999
// reason() gives the same ParseError that parse_member_id would return.
class InvalidMemberId : public std::invalid_argument {
public:
    // Builds the what() message from the text and the reason. The text is
    // copied into the message, so the exception stays valid after the
    // caller's characters are gone.
    InvalidMemberId(std::string_view text, ParseError reason);
    [[nodiscard]] ParseError reason() const noexcept { return reason_; }

private:
    ParseError reason_;
};

// Postcondition: returns a valid MemberId. Throws InvalidMemberId otherwise.
// For text that should always be valid, such as saved data: the caller can
// use the result at once, and a failure goes to a catch further up.
[[nodiscard]] MemberId member_id_from(std::string_view text);
// [/snippet:exceptions]

}  // namespace lld::errors
