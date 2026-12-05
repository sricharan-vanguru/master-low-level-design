#pragma once

// PRC-06, snippet 8 reworked: the one format that is needed, as one function.
// Ownership: none. Thread safety: none needed.

#include <iomanip>
#include <sstream>
#include <string>

namespace prc_smell_fixed {

// [snippet:fixed]
// The wall display's text for a temperature in Celsius, with one digit after
// the point: 21.0 becomes "21.0 C".
inline std::string display_text(double celsius) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(1) << celsius << " C";
    return out.str();
}
// [/snippet:fixed]

}  // namespace prc_smell_fixed
