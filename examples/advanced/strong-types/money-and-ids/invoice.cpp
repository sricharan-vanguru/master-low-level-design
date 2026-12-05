#include "invoice.hpp"

#include <stdexcept>
#include <utility>

namespace pay {

Quantity::Quantity(int count) : count_(count) {
    if (count < 1) {
        throw std::invalid_argument("quantity must be at least 1, got " + std::to_string(count));
    }
}

Discount Discount::basis_points(int points) {
    if (points < 0 || points > 10'000) {
        throw std::invalid_argument("discount must be 0 to 10000 basis points, got " +
                                    std::to_string(points));
    }
    return Discount(points);
}

// [snippet:apply]
// Works out the discount, `off`, in minor units, rounded to the nearest
// unit with halves away from zero, then subtracts it from the amount.
// The exact discount is units * points_ / 10000.
Money Discount::apply_to(Money amount) const {
    // amount * points / 10000 could overflow, so split amount into a part
    // that divides exactly and a remainder below 10000.
    // units == whole * 10000 + rest, so the exact discount is
    // whole * points_ (exact, no fraction) plus rest * points_ / 10000.
    const std::int64_t units = amount.minor_units();
    const std::int64_t whole = units / 10'000;
    const std::int64_t rest = units % 10'000;  // same sign as units
    // Integer division drops the fraction (rounds toward zero). Adding half
    // of 10000 first, with the sign of rest, makes it round to the nearest
    // instead: 2.5 becomes 3, and -2.5 becomes -3.
    const std::int64_t half = rest < 0 ? -5'000 : 5'000;
    // rest * points_ is at most 9999 * 10000 in size, far from overflowing.
    // Example, EUR 16.22 at 12.5%: whole 0, rest 1622, and
    // (1622 * 1250 + 5000) / 10000 = 2032500 / 10000 = 203, so off is 203.
    const std::int64_t off = whole * points_ + (rest * points_ + half) / 10'000;
    // off always lies between 0 and units (it equals units at 100%), so
    // this subtraction stays in range: 1622 - 203 = 1419, EUR 14.19.
    return amount - Money::from_minor(off, amount.currency());
}
// [/snippet:apply]

std::string to_string(Discount discount) {
    const int points = discount.in_basis_points();
    std::string text = std::to_string(points / 100);
    if (const int rest = points % 100; rest != 0) {
        text += rest % 10 == 0 ? "." + std::to_string(rest / 10)
                               : (rest < 10 ? ".0" : ".") + std::to_string(rest);
    }
    return text + "%";
}

Invoice::Invoice(InvoiceId id, CustomerId customer, Currency currency)
    : id_(id), customer_(customer), currency_(currency), subtotal_(Money::from_minor(0, currency)) {}

// [snippet:add-line]
void Invoice::add_line(std::string description, Quantity quantity, Money unit_price) {
    // Compute everything that can throw before changing anything. push_back
    // has the strong guarantee itself; assigning a Money cannot throw.
    // Step 1, nothing changed yet: may throw std::overflow_error.
    const Money line_total = unit_price * quantity.count();
    // Still nothing changed. + checks the currencies, so a price in another
    // currency than the invoice's throws here, before the line is stored.
    const Money new_subtotal = subtotal_ + line_total;  // CurrencyMismatch, overflow
    // Step 2, the first change. If push_back throws (out of memory), the
    // vector is left as it was. std::move hands the string to the Line.
    lines_.push_back(Line{std::move(description), quantity, unit_price});
    // Step 3: cannot throw, so the line and the subtotal change together.
    subtotal_ = new_subtotal;
}
// [/snippet:add-line]

}  // namespace pay
