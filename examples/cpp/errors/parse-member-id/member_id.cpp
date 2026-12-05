// CPP-14 example: one parser, two failure styles.
//
// Ownership and thread safety: see member_id.hpp.
#include "member_id.hpp"

#include <charconv>
#include <string>

namespace lld::errors {

MemberId::MemberId(int number) : number_(number) {
    if (number < 1 || number > max_number) {
        throw std::out_of_range("member number must be 1 to 999999");
    }
}

std::string MemberId::text() const { return "M-" + std::to_string(number_); }

std::string_view describe(ParseError error) noexcept {
    switch (error) {
        case ParseError::empty: return "the text is empty";
        case ParseError::missing_prefix: return "it does not start with \"M-\"";
        case ParseError::not_a_number: return "the part after \"M-\" is not a number";
        case ParseError::out_of_range: return "the number is not between 1 and 999999";
    }
    return "unknown error";
}

// [snippet:parse-impl]
// The one real parser. Each check returns the first problem it finds, in
// order, so the code after a check only runs for text that passed it. Every
// return is either a ParseError or a MemberId; both convert to ParseResult.
ParseResult parse_member_id(std::string_view text) noexcept {
    if (text.empty()) return ParseError::empty;
    constexpr std::string_view prefix = "M-";
    // The first two characters must be exactly "M-". substr gives fewer
    // characters if the text is shorter ("M" alone), which cannot match.
    if (text.substr(0, prefix.size()) != prefix) return ParseError::missing_prefix;

    // The rest, after "M-": "1042" for "M-1042". It may be empty ("M-").
    const std::string_view digits = text.substr(prefix.size());
    // Pointers to the first character and to one past the last: the range
    // std::from_chars reads.
    const char* const first = digits.data();
    const char* const last = digits.data() + digits.size();
    int number = 0;
    // Reads an int from the start of the range into `number`. It never
    // throws; it returns where it stopped (`end`) and a std::errc (`error`),
    // unpacked here into two names by a structured binding. std::errc{} means
    // success; result_out_of_range means the digits were too big for an int.
    const auto [end, error] = std::from_chars(first, last, number);
    // Rule out signs before looking at `error`: "M--5" would otherwise be
    // read as the number -5 and reported as out_of_range, not not_a_number.
    if (digits.empty() || digits.front() == '-' || digits.front() == '+') {
        return ParseError::not_a_number;  // from_chars accepts a leading '-'
    }
    if (error == std::errc::result_out_of_range) return ParseError::out_of_range;
    // Any other error (no digits at the start), or digits followed by
    // something else ("M-12x", "M-12 "), so reading stopped before `last`.
    if (error != std::errc{} || end != last) return ParseError::not_a_number;
    // A clean int, but it must also fit the MemberId range: "M-0" and
    // "M-1000000" are numbers, just not member numbers.
    if (number < 1 || number > MemberId::max_number) return ParseError::out_of_range;

    return MemberId(number);  // cannot throw: the precondition was just checked
}

// The optional style, built on the parser so the two cannot disagree.
// std::get_if<MemberId>(&result) returns a pointer to the MemberId inside
// the variant if that is what it holds, and nullptr otherwise. The pointer is
// declared inside the `if`, so the branch runs only when it is not null.
std::optional<MemberId> try_parse_member_id(std::string_view text) noexcept {
    ParseResult result = parse_member_id(text);
    if (const MemberId* id = std::get_if<MemberId>(&result)) return *id;  // copy the ID out
    return std::nullopt;  // the variant held a ParseError: report "no ID"
}

// The part after `:` passes the finished message to the base class,
// std::invalid_argument, which stores it for what(). std::string(text) and
// std::string(describe(reason)) turn the string_views into strings, because
// a string_view cannot be joined with + to text in quotes.
InvalidMemberId::InvalidMemberId(std::string_view text, ParseError reason)
    : std::invalid_argument("invalid member ID \"" + std::string(text) +
                            "\": " + std::string(describe(reason))),
      reason_(reason) {}

// The exception style, also built on the parser. If the variant holds a
// ParseError, throw it inside an InvalidMemberId. Otherwise it must hold a
// MemberId, so std::get<MemberId> is safe (std::get throws
// std::bad_variant_access only when asked for the type that is not held).
MemberId member_id_from(std::string_view text) {
    ParseResult result = parse_member_id(text);
    if (const ParseError* error = std::get_if<ParseError>(&result)) {
        throw InvalidMemberId(text, *error);
    }
    return std::get<MemberId>(result);
}
// [/snippet:parse-impl]

}  // namespace lld::errors
