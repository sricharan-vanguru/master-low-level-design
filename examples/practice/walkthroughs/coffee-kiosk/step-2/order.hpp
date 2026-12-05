#pragma once

#include <optional>
#include <set>
#include <string>
#include <variant>
#include <vector>

#include "menu.hpp"
#include "money.hpp"
#include "rejection.hpp"

namespace kiosk {

// [snippet:order]
// Limits the shop chose when asked "how many drinks can one order hold?":
// a line has 1 to 10 of the same drink, and an order at most 20 drinks in
// all, so one person cannot block the bar with a 200-drink order.
inline constexpr int max_quantity_per_line = 10;
inline constexpr int max_drinks_per_order = 20;

// What the customer asked for on one line of the screen. options is a set,
// so an option can appear at most once and the type itself rules out
// "oat milk, oat milk" (a double shot would be its own option).
struct LineRequest {
    std::string item_id;
    Size size = Size::medium;
    std::set<Option> options;
    int quantity = 1;
};

// A line that passed every check, priced from the menu when it was added.
// The name and prices are copied, not pointed at: an order does not need
// the Menu to stay alive, and a later menu change does not reprice it.
struct OrderLine {
    LineRequest request;
    std::string name;
    Money unit_price;  // the size's price plus each option's price
    Money line_total;  // unit_price * quantity
};

// Either the priced line or why the request was refused.
using LineResult = std::variant<OrderLine, Rejection>;

// The one place a line is checked against the menu and priced. It refuses
// an unknown item, a size the item is not sold in, an option the item does
// not allow, and a quantity outside 1 to max_quantity_per_line. It does not
// know about the rest of the order; Order::add checks the order's limit.
[[nodiscard]] LineResult price_line(const Menu& menu, const LineRequest& request);

// An order being built on the kiosk screen, line by line. It is a value:
// copying it copies the lines, and it holds no pointer into the Menu.
class Order {
public:
    // Prices the request with price_line and adds it, or returns why not:
    // any refusal from price_line, or order_too_large if the order would go
    // over max_drinks_per_order. A refused line leaves the order unchanged.
    std::optional<Rejection> add(const Menu& menu, const LineRequest& request);

    [[nodiscard]] const std::vector<OrderLine>& lines() const { return lines_; }
    [[nodiscard]] bool empty() const { return lines_.empty(); }
    [[nodiscard]] int drink_count() const;  // the quantities added up
    // The line totals added up, before any promotion; 0.00 when empty.
    // Called total() in step 1. Renamed in step 2 because the price now
    // also depends on the time: see quote() in promotion.hpp.
    [[nodiscard]] Money subtotal() const;

private:
    std::vector<OrderLine> lines_;
};
// [/snippet:order]

}  // namespace kiosk
