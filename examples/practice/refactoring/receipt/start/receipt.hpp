// PRC-08 task 1, start code. It works, and the characterization tests in
// tests/characterization.cpp pass, but one long function checks the input,
// applies the 3-for-2 rule, two coupons, and VAT, and formats the text, all
// mixed together. The money formatting is written out five times. None of the rules
// can be tested without comparing the whole receipt text.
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

// Builds the till receipt for a cart and an optional coupon code ("" for
// none). Throws std::invalid_argument for a quantity below 1 or a negative
// price. Every third item of the same line is free ("3 for 2"). SAVE10 takes
// 10% off, rounded down to the penny; FIVEOFF takes 5.00 off a subtotal of
// at least 20.00. Prices include VAT at 20%, so the VAT part is one sixth of
// the total, rounded down.
inline std::string receipt(const std::vector<CartLine>& lines, const std::string& coupon) {
    std::string out;
    std::int64_t subtotal = 0;
    int items = 0;
    for (const CartLine& line : lines) {
        if (line.quantity < 1) {
            throw std::invalid_argument("quantity must be at least 1: " + line.name);
        }
        if (line.unit_pence < 0) {
            throw std::invalid_argument("price must not be negative: " + line.name);
        }
        std::int64_t cost = line.unit_pence * line.quantity;
        // 3 for 2: one item free for each full group of three.
        if (line.quantity >= 3) {
            cost -= (line.quantity / 3) * line.unit_pence;
        }
        subtotal += cost;
        items += line.quantity;
        // Pounds, a dot, then two digits of pence: 1205 becomes "12.05".
        std::string amount = std::to_string(cost / 100) + "." +
                             (cost % 100 < 10 ? "0" : "") + std::to_string(cost % 100);
        out += line.name + " x" + std::to_string(line.quantity) + "  " + amount + "\n";
    }

    std::int64_t discount = 0;
    if (coupon == "SAVE10") {
        discount = subtotal / 10;  // integer division rounds down
    } else if (coupon == "FIVEOFF") {
        if (subtotal >= 2000) {
            discount = 500;
        }
    } else if (!coupon.empty()) {
        out += "Coupon " + coupon + " not recognised\n";
    }
    const std::int64_t total = subtotal - discount;

    out += "Items: " + std::to_string(items) + "\n";
    out += "Subtotal  " + std::to_string(subtotal / 100) + "." +
           (subtotal % 100 < 10 ? "0" : "") + std::to_string(subtotal % 100) + "\n";
    if (discount > 0) {
        out += "Discount  -" + std::to_string(discount / 100) + "." +
               (discount % 100 < 10 ? "0" : "") + std::to_string(discount % 100) + "\n";
    }
    out += "Total  " + std::to_string(total / 100) + "." + (total % 100 < 10 ? "0" : "") +
           std::to_string(total % 100) + "\n";
    const std::int64_t vat = total / 6;  // the VAT inside a price that includes 20%
    out += "of which VAT  " + std::to_string(vat / 100) + "." + (vat % 100 < 10 ? "0" : "") +
           std::to_string(vat % 100) + "\n";
    return out;
}

}  // namespace prc_refactor_receipt
