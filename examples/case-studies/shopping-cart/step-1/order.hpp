#pragma once

#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "ids.hpp"
#include "pricing.hpp"

namespace shop {

// [snippet:order]
// Where an order is in its life. The only moves are from
// awaiting_payment to one of the other two.
enum class OrderStatus {
    awaiting_payment,  // stock reserved; the charge has no answer yet
    paid,              // charged; the stock is sold
    payment_failed,    // declined; the stock is available again
};

// A name for printing. The switch has no default, so that the compiler
// warns if a new status is added and not named here; the return after it
// is never reached for a valid status.
[[nodiscard]] constexpr std::string_view to_string(OrderStatus status) {
    switch (status) {
        case OrderStatus::awaiting_payment: return "awaiting payment";
        case OrderStatus::paid: return "paid";
        case OrderStatus::payment_failed: return "payment failed";
    }
    return "?";
}

// An order keeps the quote it was placed at: what the customer agreed to
// pay, even if a price changes a minute later. Its status moves once,
// from awaiting_payment to paid or to payment_failed.
class Order {
public:
    // Takes each part by value and moves it in: the caller copies or moves
    // once, and the order owns its own copy of the quote.
    Order(OrderId id, CustomerId customer, Quote quote)
        : id_(std::move(id)), customer_(std::move(customer)), quote_(std::move(quote)) {}

    [[nodiscard]] const OrderId& id() const noexcept { return id_; }
    [[nodiscard]] const CustomerId& customer() const noexcept { return customer_; }
    [[nodiscard]] const Quote& quote() const noexcept { return quote_; }
    [[nodiscard]] Money total() const noexcept { return quote_.total; }
    [[nodiscard]] OrderStatus status() const noexcept { return status_; }
    // Why the payment failed; empty unless it did.
    [[nodiscard]] const std::string& failure() const noexcept { return failure_; }

    // Both throw std::logic_error unless the order awaits payment.
    void mark_paid() {
        expect_awaiting();
        status_ = OrderStatus::paid;
    }
    void mark_failed(std::string reason) {
        expect_awaiting();
        failure_ = std::move(reason);
        status_ = OrderStatus::payment_failed;
    }

private:
    // The guard both moves share: a second move is a bug in the caller.
    void expect_awaiting() const {
        if (status_ != OrderStatus::awaiting_payment) {
            throw std::logic_error(id_.str() + " is already " + std::string(to_string(status_)));
        }
    }

    OrderId id_;
    CustomerId customer_;
    Quote quote_;
    OrderStatus status_ = OrderStatus::awaiting_payment;
    std::string failure_;
};
// [/snippet:order]

}  // namespace shop
