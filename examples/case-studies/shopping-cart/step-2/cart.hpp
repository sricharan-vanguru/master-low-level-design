#pragma once

#include <cstddef>
#include <vector>

#include "ids.hpp"

namespace shop {

// [snippet:cart]
// One line of a cart: which product, and how many.
struct CartLine {
    Sku sku;
    int quantity = 0;

    // Two lines are equal when both members are; the tests compare carts.
    friend bool operator==(const CartLine&, const CartLine&) = default;
};

// The answer to a change to the cart. A refusal is a normal answer, not an
// exception: a customer typing 0 or 99 is not a bug.
enum class CartChange {
    ok,
    bad_quantity,    // below one, or above the most for one line
    too_many_lines,  // a new line in a full cart
    not_in_cart,     // set_quantity for a SKU with no line
};

// What a customer means to buy: SKUs and quantities, nothing else. Always
// valid: one line per SKU, each quantity from 1 to max_quantity, at most
// max_lines lines. A change that would break a rule is refused and
// changes nothing. The cart does not look at the catalog or the stock:
// both can change before checkout, which checks them again.
class Cart {
public:
    static constexpr int max_quantity = 20;       // per line
    static constexpr std::size_t max_lines = 30;  // per cart

    // Adds quantity to the SKU's line, or adds a line.
    [[nodiscard]] CartChange add(const Sku& sku, int quantity);
    // Sets the quantity of the SKU's line; 0 removes the line.
    [[nodiscard]] CartChange set_quantity(const Sku& sku, int quantity);
    void clear() noexcept { lines_.clear(); }

    [[nodiscard]] const std::vector<CartLine>& lines() const noexcept { return lines_; }
    [[nodiscard]] bool empty() const noexcept { return lines_.empty(); }

private:
    std::vector<CartLine> lines_;  // in the order the customer added them
};
// [/snippet:cart]

}  // namespace shop
