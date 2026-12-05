#pragma once

#include <string>

// Plain records shared by both designs. They have no rules of their own.
// [snippet:common]
struct Customer {
    std::string name;
    std::string email;
    std::string country;  // ISO code, such as "IE"
};

struct Line {
    std::string description;
    int quantity = 0;
    int unit_cents = 0;
};
// [/snippet:common]

// 1495 -> "14.95". Both designs print money the same way. Assumes
// cents >= 0: a credit note (a negative amount) would need a change.
inline std::string euros(int cents) {
    const int whole = cents / 100;
    const int rest = cents % 100;
    return std::to_string(whole) + (rest < 10 ? ".0" : ".") + std::to_string(rest);
}

// Tax on an amount, rounded to the nearest cent (halves round up).
inline int tax_on(int cents, int percent) { return (cents * percent + 50) / 100; }
