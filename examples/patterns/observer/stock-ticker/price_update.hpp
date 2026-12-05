#pragma once

#include <string>

// [snippet:update]
// One price change, as the exchange reports it. A plain struct: just two
// public pieces of data, no behaviour. Prices are whole cents in an int, not
// a double, so 99.50 is stored exactly as 9950 with no rounding error.
struct PriceUpdate {
    std::string symbol;  // e.g. "ACME"
    int cents = 0;       // the new price, in cents
};

// Formats cents as "101.50": whole units, a dot, then always two digits,
// so 2000 becomes "20.00" and 9905 becomes "99.05". Written for prices,
// which are never negative.
std::string money(int cents);
// [/snippet:update]
