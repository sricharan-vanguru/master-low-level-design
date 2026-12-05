// ADV-03 example: an invoice whose API cannot be called with its
// arguments swapped, with a quantity and a discount whose rules are
// checked once, when they are made.
//
// Ownership: Invoice owns its lines by value. Thread safety: none; use
// one Invoice from one thread at a time.
#pragma once

#include "ids.hpp"
#include "money.hpp"

#include <string>
#include <vector>

namespace pay {

// [snippet:quantity]
// A number of items: at least 1. The check runs once, in the constructor,
// so every function that takes a Quantity can rely on it without checking.
class Quantity {
public:
    // Throws std::invalid_argument if count < 1.
    // `explicit`: an int never turns into a Quantity silently, so a function
    // that takes a Quantity cannot be handed a bare number by mistake.
    explicit Quantity(int count);

    [[nodiscard]] int count() const noexcept { return count_; }

    friend bool operator==(Quantity, Quantity) noexcept = default;

private:
    int count_;  // set once in the constructor; no setter, so it stays >= 1
};
// [/snippet:quantity]

// [snippet:discount]
// A discount from 0% to 100%, held in basis points (hundredths of a
// percent) so that 12.5% is exact.
// The only ways to make one are the two static factories below, whose
// names say what the number means; the constructor is private.
class Discount {
public:
    // 0 basis points: no discount at all.
    [[nodiscard]] static Discount none() noexcept { return Discount(0); }

    // Throws std::invalid_argument unless 0 <= points <= 10000.
    // basis_points(1250) is 12.5%, and 10000 is 100%.
    [[nodiscard]] static Discount basis_points(int points);

    [[nodiscard]] int in_basis_points() const noexcept { return points_; }

    // The amount after the discount. The discount itself is rounded to the
    // nearest minor unit, with halves rounded away from zero, so EUR 0.05
    // at 50% is EUR 0.02 (a discount of EUR 0.03). Cannot overflow.
    [[nodiscard]] Money apply_to(Money amount) const;

    friend bool operator==(Discount, Discount) noexcept = default;

private:
    // Does not check: only none() and basis_points(), which have already
    // checked the number, may call it.
    explicit Discount(int points) noexcept : points_(points) {}
    int points_;
};
// [/snippet:discount]

[[nodiscard]] std::string to_string(Discount discount);  // "12.5%"

struct Line {
    std::string description;
    Quantity quantity;
    Money unit_price;
};

// [snippet:invoice]
// One invoice: who it is for, its currency, its lines, and a running
// subtotal. It owns its lines by value, in a vector.
// Invariant: subtotal_ always equals the sum of quantity * unit_price over
// lines_, and every line is in currency_. add_line is the only function
// that changes either, and it keeps the two in step.
class Invoice {
public:
    // The id types differ, so passing the customer first does not compile.
    Invoice(InvoiceId id, CustomerId customer, Currency currency);

    [[nodiscard]] InvoiceId id() const noexcept { return id_; }
    [[nodiscard]] CustomerId customer() const noexcept { return customer_; }
    [[nodiscard]] Currency currency() const noexcept { return currency_; }
    [[nodiscard]] const std::vector<Line>& lines() const noexcept { return lines_; }

    // Throws CurrencyMismatch if unit_price is not in the invoice's
    // currency, and std::overflow_error if a total would not fit. If it
    // throws, the invoice is unchanged (the strong guarantee).
    // description is taken by value and moved into the new line, so a
    // caller passing a temporary string pays for no copy.
    void add_line(std::string description, Quantity quantity, Money unit_price);

    [[nodiscard]] Money subtotal() const noexcept { return subtotal_; }
    // The subtotal after the discount. Not noexcept: apply_to uses Money's
    // subtraction, which is allowed to throw, although for a valid discount
    // it never does. The invoice itself is not changed (const).
    [[nodiscard]] Money total(Discount discount) const { return discount.apply_to(subtotal_); }

private:
    InvoiceId id_;
    CustomerId customer_;
    Currency currency_;
    std::vector<Line> lines_;
    Money subtotal_;  // always the sum of the lines
};
// [/snippet:invoice]

}  // namespace pay
