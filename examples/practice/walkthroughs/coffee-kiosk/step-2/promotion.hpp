#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clock.hpp"
#include "menu.hpp"
#include "money.hpp"
#include "order.hpp"

namespace kiosk {

// Step 2, the changed requirement: "happy hour, 20% off large drinks
// between 16:00 and 18:00".
//
// What made it cheap: step 1 priced every line in one function,
// price_line, and kept money in integer cents. The menu price of each
// line is still worked out there, unchanged; the discount is a separate
// step on top (quote, below), so none of the step-1 checks had to change.
// What made it cost more: step 1 treated Order::total() as the price, and
// an order's price did not depend on time. Now it does, so total() became
// subtotal() (the price before discounts), every caller that showed a
// total had to switch to a Quote, and the queue needed a clock.

// [snippet:percent-off]
// The rounding rule, in the one place a discount is worked out: percent
// of amount, rounded to the nearest cent, a half cent rounding up. 25% of
// 4.50 is 1.125, so 1.13 off; 15% of 4.55 is 0.6825, so 0.68 off.
// Adding 50 before dividing by 100 is what turns "round down" into
// "round to nearest, half up". Expects amount >= 0 and 0 <= percent <= 100.
[[nodiscard]] constexpr Money percent_off(Money amount, int percent) {
    return {(amount.cents * percent + 50) / 100};
}
// [/snippet:percent-off]

// [snippet:promotion]
// A time-boxed discount on every drink of one size, options included. The
// window includes its start and excludes its end: 16:00 to 18:00 covers
// 16:00 up to 17:59, and an order placed at 18:00 pays full price.
struct Promotion {
    std::string name;
    Size size = Size::large;
    int percent = 0;  // 1 to 100
    TimeOfDay starts;
    TimeOfDay ends;
};

// The promotions the shop is running. Checked once, when built, and never
// changed afterwards, so a pointer from best_for stays valid as long as
// this object exists and is not assigned a new value.
class Promotions {
public:
    Promotions() = default;  // no promotions: everything at menu price

    // Throws std::invalid_argument if a promotion has an empty name, a
    // percent outside 1 to 100, a time outside the day, or a window that
    // does not end after it starts.
    explicit Promotions(std::vector<Promotion> promotions);

    // The promotion for a line of this size at this time, or nullptr if
    // none applies. Promotions never add up: if two apply, the bigger
    // percent wins, and on a tie the one listed first.
    [[nodiscard]] const Promotion* best_for(Size size, TimeOfDay time) const;

private:
    std::vector<Promotion> promotions_;
};
// [/snippet:promotion]

// [snippet:quote]
// One line of an order with its discount, if any.
struct QuotedLine {
    OrderLine line;
    std::optional<std::string> promotion;  // the name of the promotion used, if any
    Money discount;                        // percent_off(line.line_total, percent), or 0.00
    Money total;                           // line.line_total - discount
};

// What the customer pays for an order at a given time.
struct Quote {
    std::vector<QuotedLine> lines;
    Money subtotal;  // the line totals before discounts (Order::subtotal())
    Money discount;  // the line discounts added up
    Money total;     // subtotal - discount
};

// Prices the order as it would be at `time`. Each line gets at most one
// promotion, and its discount is rounded once, on the whole line
// (unit price times quantity), by percent_off. Rounding each drink instead
// would give a different answer: three drinks of 4.50 at 25% are 3.38 off
// as one line, but 1.13 * 3 = 3.39 off drink by drink.
[[nodiscard]] Quote quote(const Order& order, const Promotions& promotions, TimeOfDay time);
// [/snippet:quote]

}  // namespace kiosk
