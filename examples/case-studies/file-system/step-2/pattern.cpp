#include "pattern.hpp"

#include <cstddef>

namespace memfs {

bool matches(std::string_view name, std::string_view pattern) noexcept {
    constexpr std::size_t none = std::string_view::npos;
    std::size_t n = 0;          // next character of the name to match
    std::size_t p = 0;          // next character of the pattern to use
    std::size_t star = none;    // where the last '*' seen is in the pattern
    std::size_t star_took = 0;  // where the name goes on after that '*' (what it took ends here)
    while (n < name.size()) {
        // '*' is tested first: a '*' in the pattern is always a wildcard,
        // even when the name holds a real '*' at this place.
        if (p < pattern.size() && pattern[p] == '*') {
            // Try the '*' taking no characters first; remember where it is.
            star = p;
            star_took = n;
            ++p;
        } else if (p < pattern.size() && (pattern[p] == '?' || pattern[p] == name[n])) {
            // One character matched: move on in both.
            ++n;
            ++p;
        } else if (star != none) {
            // A mismatch after a '*': let that '*' take one more character
            // of the name and try the rest of the pattern again from there.
            ++star_took;
            n = star_took;
            p = star + 1;
        } else {
            return false;  // a mismatch, and no '*' to stretch
        }
    }
    // The name is used up. What is left of the pattern must be all '*',
    // since each can match nothing.
    while (p < pattern.size() && pattern[p] == '*') ++p;
    return p == pattern.size();
}

}  // namespace memfs
