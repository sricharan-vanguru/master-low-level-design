#pragma once

#include <string>
#include <vector>

// The data every version shares. Only the code that uses it changes.

// [snippet:data]
// The three kinds of tool. The kind decides the extra rules: power tools
// take a deposit, heavy equipment has a two-day minimum. `enum class`
// keeps the names inside the type: Category::power, not just power.
enum class Category { hand, power, heavy };

// A tool the shop hires out. Money is a whole number of cents in a
// `long long` (1500 is 15.00), so there is no floating-point rounding.
struct Tool {
    std::string name;
    Category category;
    long long daily_rate_cents;
};

// One hire: which tool, for how many days. The Tool is held by value, a
// copy, so a Hire does not depend on any other object staying alive.
struct Hire {
    Tool tool;
    int days;  // at least 1
};

// A customer and everything they hired, in order.
struct Customer {
    std::string name;
    std::vector<Hire> hires;
};
// [/snippet:data]
