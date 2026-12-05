#include "cart.hpp"

#include <algorithm>

namespace shop {

// Checks the new total for the line, then the number of lines, and only
// then changes anything, so that a refusal leaves the cart as it was.
CartChange Cart::add(const Sku& sku, int quantity) {
    // The SKU's line, or lines_.end() if there is none. The lambda is the
    // test find_if applies to each line; [&] lets it read sku.
    const auto line = std::find_if(lines_.begin(), lines_.end(), [&](const CartLine& l) { return l.sku == sku; });
    const int already = line == lines_.end() ? 0 : line->quantity;
    // "quantity > max - already" is "already + quantity > max", written so
    // that the sum is never worked out and so cannot overflow.
    if (quantity < 1 || quantity > max_quantity - already) return CartChange::bad_quantity;
    if (line != lines_.end()) {
        line->quantity += quantity;  // more of a line never needs a new line
        return CartChange::ok;
    }
    if (lines_.size() == max_lines) return CartChange::too_many_lines;
    lines_.push_back({sku, quantity});
    return CartChange::ok;
}

CartChange Cart::set_quantity(const Sku& sku, int quantity) {
    const auto line = std::find_if(lines_.begin(), lines_.end(), [&](const CartLine& l) { return l.sku == sku; });
    if (line == lines_.end()) return CartChange::not_in_cart;
    if (quantity < 0 || quantity > max_quantity) return CartChange::bad_quantity;
    if (quantity == 0) {
        lines_.erase(line);  // keeps the other lines in their order
    } else {
        line->quantity = quantity;
    }
    return CartChange::ok;
}

}  // namespace shop
