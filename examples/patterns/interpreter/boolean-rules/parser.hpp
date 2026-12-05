#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>

#include "expression.hpp"

namespace rules {

// [snippet:parser]
// Thrown for a rule that does not follow the grammar. position() is the
// index in the text where the problem was found.
// Index 0 is the first character. Deriving from std::runtime_error gives
// it what(), the message, which also ends with " at position N".
class ParseError : public std::runtime_error {
public:
    ParseError(const std::string& message, std::size_t position);
    std::size_t position() const noexcept { return position_; }

private:
    std::size_t position_;
};

// Grammar, loosest first:
// (Read := as "is made of", { ... } as "repeated zero or more times", | as
// "or", and quoted words as literal text. The lower a line, the tighter
// it binds: "not" before "and", "and" before "or".)
//   rule    := and_rule { "or" and_rule }
//   and_rule := not_rule { "and" not_rule }
//   not_rule := "not" not_rule | primary
//   primary  := fact | "(" rule ")"
// A fact must be one of `known`. Text longer than max_length, or nested
// deeper than max_depth, is refused, so a rule's tree stays small.
// `inline constexpr`: compile-time constants that every file including
// this header shares as one definition.
inline constexpr std::size_t max_length = 1000;
inline constexpr int max_depth = 50;

// Turns rule text into a tree and returns its root, which the caller now
// owns. Throws ParseError if the text is too long, too deep, names an
// unknown fact, or breaks the grammar; no tree is returned in that case.
[[nodiscard]] ExpressionPtr parse(std::string_view text, const Names& known);
// [/snippet:parser]

}  // namespace rules
