#pragma once

#include <string>
#include <string_view>

#include "hire.hpp"

// After step 2: the pricing rules and the money format each have a name
// and one home. The statement still totals and formats in one loop.
namespace v2 {

// [snippet:extracted]
// The charge for one hire, in cents, with every pricing rule applied
// (heavy minimum, then the week rule). Throws std::invalid_argument if the
// hire is shorter than one day.
long long hire_cents(const Hire& hire);
// The refundable deposit for one hire: 5000 cents for a power tool, else 0.
long long deposit_cents(const Hire& hire);
// The one home of the money format.
std::string money(long long cents);  // 1234 -> "12.34"
// "hand", "power", or "heavy". std::string_view: a read-only view of text
// that already exists (here, string literals), so nothing is copied.
std::string_view category_name(Category category);

// The same output as v1::statement, built from the functions above.
std::string statement(const Customer& customer);
// [/snippet:extracted]

}  // namespace v2
