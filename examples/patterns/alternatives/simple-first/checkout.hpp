#pragma once

#include <string>
#include <vector>

#include "delivery.hpp"

// [snippet:receipt]
// One line in the cart: what, the price of one, and how many.
struct CartLine {
    std::string name;
    int unit_price_cents = 0;
    int quantity = 0;
};

// The result of checking out, as a plain value. The total is not stored:
// total_cents() works it out each time, so it can never disagree with
// the two parts. The defaulted == lets a test compare a whole receipt in
// one check.
struct Receipt {
    int subtotal_cents = 0;
    int delivery_cents = 0;
    std::string delivery;  // as describe() shows it

    int total_cents() const { return subtotal_cents + delivery_cents; }
    bool operator==(const Receipt&) const = default;
};

// The simple form: work out the receipt and return it. The subtotal is the
// sum of price times quantity over the lines; the delivery fee and text
// come from delivery_fee_cents and describe. No listeners and no stored
// state: the caller gets the result and decides what to do with it.
// Throws std::invalid_argument for an empty cart, a quantity below 1, or
// a negative price. Amounts are assumed small enough not to overflow.
Receipt check_out(const std::vector<CartLine>& cart, const Delivery& delivery);

// "subtotal 44.96 + locker L-17 1.99 = 46.95"
std::string format_receipt(const Receipt& receipt);

// "12.50" for 1250, "0.05" for 5; throws std::invalid_argument for a
// negative amount.
std::string money(int cents);
// [/snippet:receipt]

namespace pattern {

// [snippet:observer-pattern]
// Observer, used where only one listener, the receipt printer, ever subscribes.
// A listener is anything that wants to hear about a finished checkout: it
// derives from this interface and supplies checked_out.
class CheckoutListener {
public:
    virtual ~CheckoutListener() = default;
    // Called for each checkout with its receipt. The reference is valid
    // only during the call; a listener that wants to keep it must copy it.
    virtual void checked_out(const Receipt& receipt) = 0;
};

// The subject: it keeps a list of borrowed listeners and tells each of
// them about every checkout, instead of handing the receipt back.
class Checkout {
public:
    // Borrows the listener, which must stay alive until it unsubscribes or
    // the Checkout is destroyed. Listeners must not subscribe or
    // unsubscribe while check_out is telling them.
    void subscribe(CheckoutListener& listener);
    void unsubscribe(CheckoutListener& listener);

    // Works out the receipt and tells every listener, in the order they
    // subscribed; returns nothing. If a listener throws, later ones are not told.
    void check_out(const std::vector<CartLine>& cart, const Delivery& delivery);

private:
    std::vector<CheckoutListener*> listeners_;  // borrowed, never null
};

// The one listener in this program. checked_out formats the receipt and
// keeps the text, so main and the tests can read it back afterwards.
class ReceiptPrinter final : public CheckoutListener {
public:
    void checked_out(const Receipt& receipt) override;
    // Empty until the first checkout; a later checkout replaces it.
    const std::string& last_printed() const;

private:
    std::string last_printed_;
};
// [/snippet:observer-pattern]

}  // namespace pattern
