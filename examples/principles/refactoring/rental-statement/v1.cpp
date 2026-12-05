#include "v1.hpp"

#include <algorithm>
#include <cstdio>
#include <stdexcept>

namespace v1 {

// [snippet:start]
// The starting point: one function that does everything. For each hire it
// checks the days, works out the label, the deposit, and the price, and
// writes a line of text; then it writes the three totals. It returns the
// whole statement as one string. Throws std::invalid_argument for a hire
// shorter than one day (FR-5). Correct, but every rule is buried in here.
std::string statement(const Customer& customer) {
    std::string text = "Hire statement for " + customer.name + "\n";
    long long total = 0;     // the hire charges added so far, in cents
    long long deposits = 0;  // the deposits added so far, in cents
    for (const Hire& hire : customer.hires) {
        if (hire.days < 1) {
            throw std::invalid_argument{hire.tool.name + ": a hire lasts at least 1 day"};
        }
        // `days` starts as the days hired and becomes the days CHARGED;
        // hire.days itself is kept, because the printed line shows it.
        int days = hire.days;
        std::string kind;  // the category's label, for the printed line
        // One switch doing three different jobs: the label (every case),
        // the deposit (power), and the two-day minimum (heavy).
        switch (hire.tool.category) {
            case Category::hand:
                kind = "hand";
                break;
            case Category::power:
                kind = "power";
                deposits += 5000;  // refundable deposit
                break;
            case Category::heavy:
                kind = "heavy";
                days = std::max(days, 2);  // two-day minimum
                break;
        }
        // The week rule. Integer division drops the remainder, so days / 7
        // is the number of whole weeks, each charged as 5 days, and
        // days % 7 (the remainder) is the extra days, charged as they are.
        // 9 days: 9 / 7 = 1 week -> 5, plus 9 % 7 = 2, so 7 days charged.
        days = days / 7 * 5 + days % 7;  // a full week costs five days
        // `days` (an int) is converted to long long before the multiply.
        const long long amount = days * hire.tool.daily_rate_cents;
        total += amount;
        // Turn cents into "units.cents" text. snprintf writes into the
        // char buffer `money`, never more than sizeof money (32) bytes.
        // "%lld" prints amount / 100 (the whole units); "%02lld" prints
        // amount % 100 (the cents) with at least 2 digits, padded with 0:
        // 4500 -> "45.00", 1205 -> "12.05". This format is written again,
        // three more times, below.
        char money[32];
        std::snprintf(money, sizeof money, "%lld.%02lld", amount / 100, amount % 100);
        // The line shows the days HIRED (hire.days), not the days charged,
        // and `?:` picks "day" for exactly 1 and "days" otherwise.
        text += "  " + hire.tool.name + " (" + kind + "), " + std::to_string(hire.days) +
                (hire.days == 1 ? " day: " : " days: ") + money + "\n";
    }
    // A second buffer, also named `money`: the first one belonged to the
    // loop body and no longer exists here. It is reused for all three
    // totals.
    char money[32];
    std::snprintf(money, sizeof money, "%lld.%02lld", total / 100, total % 100);
    text += "Hire total: " + std::string{money} + "\n";
    std::snprintf(money, sizeof money, "%lld.%02lld", deposits / 100, deposits % 100);
    text += "Deposits (refundable): " + std::string{money} + "\n";
    std::snprintf(money, sizeof money, "%lld.%02lld", (total + deposits) / 100,
                  (total + deposits) % 100);
    text += "Amount due: " + std::string{money} + "\n";
    return text;
}
// [/snippet:start]

}  // namespace v1
