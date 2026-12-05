#pragma once

#include <string>

enum class Category { food, books, clothing, general };

// [snippet:line]
// One line of a basket: a product, its category, a unit price, a quantity.
// A plain struct of facts with no rules of its own. Money is a whole
// number of cents in a `long long`, so there is no floating-point
// rounding error.
struct Line {
    std::string item;
    Category category;
    long long unit_price_cents;
    int quantity;
};

// The line's amount before tax: unit price times quantity. Throws
// std::invalid_argument for a negative price or a quantity below 1.
long long amount_cents(const Line& line);

// Tax on `amount` at `basis_points` (1 basis point = 0.01 %, so 2000 is
// 20 %), rounded half up to a whole cent. Assumes amount * 10000 fits in
// a long long (amounts below about 9 * 10^14 cents).
// How: it computes (amount * basis_points + 5000) / 10000. Dividing by
// 10000 turns basis points into a fraction, and adding 5000 (half of
// 10000) first makes integer division round to the nearest cent instead
// of always down. Example: 3333 cents at 2000 is 6666000 + 5000 =
// 6671000, and 6671000 / 10000 is 667 (the exact tax is 666.6 cents).
// Every rule uses this one function, so rounding lives in one place.
long long tax_at(long long amount, int basis_points);
// [/snippet:line]
