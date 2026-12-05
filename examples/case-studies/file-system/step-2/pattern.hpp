#pragma once

#include <string_view>

namespace memfs {

// [snippet:pattern]
// True if the whole of `name` matches `pattern`. Matching is case-sensitive.
//   '*'  matches any run of characters, including none
//   '?'  matches exactly one character
//   any other character matches only itself
// A pattern with no '*' or '?' is therefore an exact match. There is no
// escape: a name holding a real '*' can be matched only by a wildcard.
//   matches("notes.txt", "*.txt") == true
//   matches("a.txt", "?.txt")     == true
//   matches("ab.txt", "?.txt")    == false
// No recursion and no allocation: the loop keeps the position of the last
// '*' and, when the rest fails, retries with the '*' taking one more
// character. The work is at most about name.size() * pattern.size().
[[nodiscard]] bool matches(std::string_view name, std::string_view pattern) noexcept;
// [/snippet:pattern]

}  // namespace memfs
