#pragma once

#include <string>
#include <string_view>

namespace kiosk {

// [snippet:rejection]
// Every reason the kiosk can say no. A refusal is an ordinary outcome here
// (customers tap the wrong thing all the time), so it is returned as a value
// the screen can show, not thrown. Exceptions are kept for set-up mistakes,
// such as a menu with a missing price, which are bugs, not customer errors.
enum class Problem {
    unknown_item,           // the item id is not on the menu
    size_not_offered,       // the drink is not sold in that size
    option_not_allowed,     // that option cannot go on that drink
    quantity_out_of_range,  // a line must have 1 to 10 drinks
    order_too_large,        // an order may hold at most 20 drinks
    empty_order,            // an order with no lines cannot be placed
    unknown_order,          // no placed order has that number
    step_not_allowed,       // an order moves forward one status at a time
};

// What was refused and why: the reason for code to check, the detail for
// a person to read.
struct Rejection {
    Problem problem;
    std::string detail;
};

[[nodiscard]] inline std::string_view to_string(Problem problem) {
    switch (problem) {
        case Problem::unknown_item: return "unknown item";
        case Problem::size_not_offered: return "size not offered";
        case Problem::option_not_allowed: return "option not allowed";
        case Problem::quantity_out_of_range: return "quantity out of range";
        case Problem::order_too_large: return "order too large";
        case Problem::empty_order: return "empty order";
        case Problem::unknown_order: return "unknown order";
        case Problem::step_not_allowed: return "step not allowed";
    }
    return "?";  // not reached: every enumerator is handled above
}
// [/snippet:rejection]

}  // namespace kiosk
