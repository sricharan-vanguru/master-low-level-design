// CPP-15 example: the library's source file, compiled once into fines.o
// and then into the static library.
//
// Ownership and thread safety: see fines.hpp.
#include "fines.hpp"

#include <cstdio>

namespace lld::build {

// An unnamed namespace: what is declared inside it belongs to this file
// only. Other files cannot use cents_per_day, and could reuse the name.
namespace {
constexpr int cents_per_day = 25;  // internal: not visible to other files
}  // namespace

// The definition that fines.hpp's declaration promised. `?:` reads "if
// days_late > 0, then days_late * 25, otherwise 0": no fee for being on time.
int late_fee_cents(int days_late) { return days_late > 0 ? days_late * cents_per_day : 0; }

// Splits cents into whole dollars and the cents left over, then writes them
// as text: 125 / 100 is 1 (integer division drops the fraction) and
// 125 % 100 is 25 (the remainder), giving "$1.25".
std::string format_cents(int cents) {
    // A fixed buffer of 32 characters on the stack, plenty for any int pair.
    char text[32];
    // std::snprintf writes formatted text into the buffer, never more than
    // `sizeof text` characters including the final '\0' that ends the text.
    // %d prints an int; %02d prints it with at least 2 digits, padding with a
    // zero, so 5 cents prints as "05" and 305 becomes "$3.05", not "$3.5".
    // For a negative amount the output would be wrong ("$-1.-25" for -125),
    // which is why the header says it is meant for cents >= 0.
    std::snprintf(text, sizeof text, "$%d.%02d", cents / 100, cents % 100);
    // Returning the char array builds a std::string from it: the characters
    // are copied, so the result is still valid after `text` disappears.
    return text;
}

}  // namespace lld::build
