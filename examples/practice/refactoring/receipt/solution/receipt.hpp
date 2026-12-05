// PRC-08 task 1, reference solution. The same receipt() as the start code,
// with the same output for every cart, split into named functions: one for
// money text, one per pricing rule, one that works out the numbers, and one
// that formats them. The characterization tests (start/tests) pass unchanged;
// tests/test_rules.cpp tests the rules directly.
#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace prc_refactor_receipt {

// One line of a shopping cart: what was bought, its price, and how many.
struct CartLine {
    std::string name;
    std::int64_t unit_pence = 0;  // price of one item, in pence
    int quantity = 0;
};

// [snippet:rules]
// Pounds, a dot, then two digits of pence: 1205 becomes "12.05". Only used
// for amounts that cannot be negative.
inline std::string format_pence(std::int64_t pence) {
    const std::int64_t rest = pence % 100;
    return std::to_string(pence / 100) + "." + (rest < 10 ? "0" : "") + std::to_string(rest);
}

// The cost of one cart line after "3 for 2": one item free for each full
// group of three. Throws std::invalid_argument for a quantity below 1 or a
// negative price.
inline std::int64_t line_cost(const CartLine& line) {
    if (line.quantity < 1) {
        throw std::invalid_argument("quantity must be at least 1: " + line.name);
    }
    if (line.unit_pence < 0) {
        throw std::invalid_argument("price must not be negative: " + line.name);
    }
    const int paid_items = line.quantity - line.quantity / 3;
    return line.unit_pence * paid_items;
}

// What a coupon takes off a subtotal. An unknown or empty code takes nothing
// off; whether to say so on the receipt is the formatter's job.
inline std::int64_t coupon_discount(const std::string& coupon, std::int64_t subtotal) {
    if (coupon == "SAVE10") {
        return subtotal / 10;  // 10%, rounded down to the penny
    }
    if (coupon == "FIVEOFF") {
        return subtotal >= 2000 ? 500 : 0;
    }
    return 0;
}

inline bool is_known_coupon(const std::string& coupon) {
    return coupon == "SAVE10" || coupon == "FIVEOFF";
}

// Prices include VAT at 20%, so the VAT part is one sixth, rounded down.
inline std::int64_t vat_included_in(std::int64_t total) { return total / 6; }
// [/snippet:rules]

// [snippet:priced]
// Every number on the receipt, worked out but not yet formatted.
struct PricedLine {
    std::string name;
    int quantity = 0;
    std::int64_t cost = 0;
};

struct PricedCart {
    std::vector<PricedLine> lines;
    std::string unknown_coupon;  // the code to report, or empty
    int items = 0;
    std::int64_t subtotal = 0;
    std::int64_t discount = 0;
    std::int64_t total = 0;
    std::int64_t vat = 0;
};

// Applies the rules to a cart. Throws std::invalid_argument from line_cost.
inline PricedCart price_cart(const std::vector<CartLine>& lines, const std::string& coupon) {
    PricedCart cart;
    for (const CartLine& line : lines) {
        const std::int64_t cost = line_cost(line);
        cart.lines.push_back({line.name, line.quantity, cost});
        cart.items += line.quantity;
        cart.subtotal += cost;
    }
    if (!coupon.empty() && !is_known_coupon(coupon)) {
        cart.unknown_coupon = coupon;
    }
    cart.discount = coupon_discount(coupon, cart.subtotal);
    cart.total = cart.subtotal - cart.discount;
    cart.vat = vat_included_in(cart.total);
    return cart;
}

// Turns the numbers into the receipt text, in the same order as before.
inline std::string format_receipt(const PricedCart& cart) {
    std::string out;
    for (const PricedLine& line : cart.lines) {
        out += line.name + " x" + std::to_string(line.quantity) + "  " +
               format_pence(line.cost) + "\n";
    }
    if (!cart.unknown_coupon.empty()) {
        out += "Coupon " + cart.unknown_coupon + " not recognised\n";
    }
    out += "Items: " + std::to_string(cart.items) + "\n";
    out += "Subtotal  " + format_pence(cart.subtotal) + "\n";
    if (cart.discount > 0) {
        out += "Discount  -" + format_pence(cart.discount) + "\n";
    }
    out += "Total  " + format_pence(cart.total) + "\n";
    out += "of which VAT  " + format_pence(cart.vat) + "\n";
    return out;
}

// The old entry point keeps its signature, so no caller changes.
inline std::string receipt(const std::vector<CartLine>& lines, const std::string& coupon) {
    return format_receipt(price_cart(lines, coupon));
}
// [/snippet:priced]

}  // namespace prc_refactor_receipt
