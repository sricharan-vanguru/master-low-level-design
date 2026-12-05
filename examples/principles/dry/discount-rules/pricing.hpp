#pragma once

#include <string>

#include "shop.hpp"

// [snippet:pricing]
// One piece of shared knowledge: how a percentage becomes cents. The shop
// decided to round the discount to the nearest cent (half a cent rounds up).
// Assumes 0 <= percent <= 100, and 0 <= cents well under 20 million, so
// cents * percent fits in an int.
// How the rounding works: cents * percent is the discount in hundredths
// of a cent. Adding 50 (half of 100) before the integer division, which
// drops the remainder, rounds to the nearest cent instead of always down.
// For 1999 cents at 10%: 19990 + 50 = 20040, and 20040 / 100 = 200.
// constexpr: it can also be worked out while compiling.
constexpr int percent_of(int cents, int percent) { return (cents * percent + 50) / 100; }

// Three business rules. They looked alike once; each has its own owner and
// its own reasons to change, so each has its own function.
[[nodiscard]] int member_price(const Item& item);   // 10% off everything
[[nodiscard]] int student_price(const Item& item);  // 10% off books only
[[nodiscard]] int staff_price(const Item& item);    // 25% off, at most 5.00 per item

// Each returns the price to pay, in cents. [[nodiscard]] asks the compiler
// to warn if a caller ignores it: working out a price and then dropping
// it would always be a mistake.

// The one place that knows which rule applies to which customer.
[[nodiscard]] int price_for(const Item& item, Customer customer);

// The till and the receipt both ask price_for; neither has a rule of its own.
[[nodiscard]] int till_price(const Item& item, Customer customer);
[[nodiscard]] std::string receipt_line(const Item& item, Customer customer);
// [/snippet:pricing]
