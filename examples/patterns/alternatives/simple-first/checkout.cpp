#include "checkout.hpp"

#include <algorithm>
#include <stdexcept>

// [snippet:checkout-impl]
Receipt check_out(const std::vector<CartLine>& cart, const Delivery& delivery) {
    if (cart.empty()) {
        throw std::invalid_argument{"check_out: the cart is empty"};
    }
    int subtotal = 0;
    for (const CartLine& line : cart) {
        if (line.quantity < 1 || line.unit_price_cents < 0) {
            throw std::invalid_argument{"check_out: bad line for " + line.name};
        }
        subtotal += line.unit_price_cents * line.quantity;
    }
    return Receipt{subtotal, delivery_fee_cents(delivery, subtotal), describe(delivery)};
}
// [/snippet:checkout-impl]

std::string format_receipt(const Receipt& receipt) {
    return "subtotal " + money(receipt.subtotal_cents) + " + " + receipt.delivery + " " +
           money(receipt.delivery_cents) + " = " + money(receipt.total_cents());
}

std::string money(int cents) {
    if (cents < 0) {
        throw std::invalid_argument{"money: negative amount"};
    }
    const int part = cents % 100;
    return std::to_string(cents / 100) + (part < 10 ? ".0" : ".") + std::to_string(part);
}

namespace pattern {

void Checkout::subscribe(CheckoutListener& listener) { listeners_.push_back(&listener); }

void Checkout::unsubscribe(CheckoutListener& listener) { std::erase(listeners_, &listener); }

void Checkout::check_out(const std::vector<CartLine>& cart, const Delivery& delivery) {
    const Receipt receipt = ::check_out(cart, delivery);
    for (CheckoutListener* listener : listeners_) {
        listener->checked_out(receipt);
    }
}

void ReceiptPrinter::checked_out(const Receipt& receipt) { last_printed_ = format_receipt(receipt); }

const std::string& ReceiptPrinter::last_printed() const { return last_printed_; }

}  // namespace pattern
