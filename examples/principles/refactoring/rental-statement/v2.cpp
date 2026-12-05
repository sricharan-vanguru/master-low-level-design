#include "v2.hpp"

#include <algorithm>
#include <cstdio>
#include <stdexcept>

namespace v2 {

// [snippet:extracted-impl]
long long hire_cents(const Hire& hire) {
    if (hire.days < 1) {
        throw std::invalid_argument{hire.tool.name + ": a hire lasts at least 1 day"};
    }
    // Heavy equipment is charged for at least two days. `?:` chooses:
    // for heavy, std::max(hire.days, 2) (so 1 day becomes 2); for anything
    // else, the days as hired.
    int days = hire.tool.category == Category::heavy ? std::max(hire.days, 2) : hire.days;
    // Whole weeks (days / 7, integer division) cost 5 days each; the days
    // left over (days % 7) cost one each. 7 -> 5, 9 -> 7, 15 -> 11.
    days = days / 7 * 5 + days % 7;  // a full week costs five days
    return days * hire.tool.daily_rate_cents;
}

long long deposit_cents(const Hire& hire) {
    return hire.tool.category == Category::power ? 5000 : 0;  // refundable
}

// Written once instead of four times. snprintf fills the buffer: the whole
// units (cents / 100), a dot, then the cents (cents % 100) as at least two
// digits padded with 0, so 4500 -> "45.00" and 1205 -> "12.05". Returning
// the char array builds a std::string copy of it, so the buffer can safely
// disappear when the function ends. Meant for amounts of 0 or more.
std::string money(long long cents) {
    char text[32];
    std::snprintf(text, sizeof text, "%lld.%02lld", cents / 100, cents % 100);
    return text;
}
// [/snippet:extracted-impl]

std::string_view category_name(Category category) {
    switch (category) {
        case Category::hand:
            return "hand";
        case Category::power:
            return "power";
        case Category::heavy:
            return "heavy";
    }
    return "unknown";
}

// [snippet:extracted-statement]
// The same loop as v1, but each rule is now a call with a name. The
// output is byte for byte the same, which is what the pinned test checks.
// hire_cents still throws for a hire shorter than one day.
std::string statement(const Customer& customer) {
    std::string text = "Hire statement for " + customer.name + "\n";
    long long total = 0;
    long long deposits = 0;
    for (const Hire& hire : customer.hires) {
        const long long amount = hire_cents(hire);
        total += amount;
        deposits += deposit_cents(hire);
        // std::string{...} turns the string_view into a std::string, so it
        // can be joined with + to the text around it.
        text += "  " + hire.tool.name + " (" + std::string{category_name(hire.tool.category)} +
                "), " + std::to_string(hire.days) + (hire.days == 1 ? " day: " : " days: ") +
                money(amount) + "\n";
    }
    text += "Hire total: " + money(total) + "\n";
    text += "Deposits (refundable): " + money(deposits) + "\n";
    text += "Amount due: " + money(total + deposits) + "\n";
    return text;
}
// [/snippet:extracted-statement]

}  // namespace v2
