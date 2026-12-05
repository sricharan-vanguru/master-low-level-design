// CPP-14 example: the same inputs handled in both styles.
//
// Ownership: main owns everything. Thread safety: single-threaded.
#include "member_id.hpp"

#include <array>
#include <iostream>
#include <string_view>
#include <variant>

using lld::errors::describe;
using lld::errors::InvalidMemberId;
using lld::errors::member_id_from;
using lld::errors::MemberId;
using lld::errors::parse_member_id;
using lld::errors::ParseError;

int main() {
    // [snippet:usage]
    // Error values: typed input, where a bad value is expected and handled
    // right here.
    // Four inputs: one valid, then a lowercase prefix, junk after the digits,
    // and a number outside the range.
    constexpr std::array<std::string_view, 4> typed{"M-1042", "m-1042", "M-12x", "M-0"};
    for (const std::string_view text : typed) {
        const auto result = parse_member_id(text);
        // Is it a MemberId? get_if gives a pointer to it, or nullptr if the
        // variant holds a ParseError instead.
        if (const auto* id = std::get_if<MemberId>(&result)) {
            std::cout << text << ": member " << id->number() << '\n';
        } else {
            // Not a MemberId, so it must be a ParseError: std::get is safe.
            std::cout << text << ": rejected, " << describe(std::get<ParseError>(result)) << '\n';
        }
    }

    // Exceptions: data that should always be valid, such as a saved file.
    // A bad ID is unexpected, so one handler further up deals with it.
    // The third ID is too big: member_id_from throws before its "loaded" line
    // is printed, the loop is abandoned, and control jumps to the catch below.
    try {
        for (const std::string_view saved : {"M-7", "M-19", "M-1000000"}) {
            const MemberId id = member_id_from(saved);  // parse before printing
            std::cout << "loaded " << id.text() << '\n';
        }
    } catch (const InvalidMemberId& error) {
        // Caught by const reference: no copy, and no slicing. what() is the
        // message InvalidMemberId built from the text and the reason.
        std::cout << "loading stopped: " << error.what() << '\n';
    }
    // [/snippet:usage]
}
