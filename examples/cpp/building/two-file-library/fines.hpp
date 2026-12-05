// CPP-15 example: the library's header. It declares what other files may
// use; the definitions are in fines.cpp. A declaration ends in `;` instead of
// a body: it tells the compiler the function's name, parameters, and return
// type, which is all a caller needs in order to be compiled.
//
// Ownership: plain functions on values. Thread safety: pure functions.
#pragma once

#include <string>

namespace lld::build {

// Late fee in cents: 25 cents per day late. Returns 0 if days_late <= 0.
// Precondition: days_late <= 85'899'345; a larger value overflows int.
// (85'899'345 * 25 = 2'147'483'625, just under the largest int on this
// site's compilers, 2'147'483'647. The ' marks only separate the digits.)
[[nodiscard]] int late_fee_cents(int days_late);

// Formats cents as dollars, for example 125 -> "$1.25".
// Meant for cents >= 0, which is all late_fee_cents returns.
[[nodiscard]] std::string format_cents(int cents);

}  // namespace lld::build
