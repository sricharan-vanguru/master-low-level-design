#pragma once

#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "coupon.hpp"
#include "ids.hpp"

namespace shop {

// [snippet:coupon-book]
// Where one customer's use of one coupon stands.
enum class CouponUse {
    unused,
    held,  // an order that waits for payment holds it
    used,  // a paid order used it: never again for this customer
};

// New in step 2. The coupons the shop offers, and who has used which.
// The use of a coupon moves like stock does: reserve holds it for an
// order, then commit marks it used when the order is paid, or release
// frees it when the payment fails. A concrete class, as Inventory is: it
// runs in our process, and a test uses the real one.
// Every function that takes a code normalises it first, so " save10 "
// and "SAVE10" are the same coupon.
class CouponBook {
public:
    // Stores the coupon under its normalised code. Throws
    // std::invalid_argument for a code that is empty once normalised, a
    // code already added, a percent outside 1..100, an amount that is not
    // positive, or a minimum spend below zero.
    void add(Coupon coupon);

    // The coupon, or nullptr for an unknown code. Points at the book's own
    // copy, which lives as long as the book: there is no way to remove one.
    [[nodiscard]] const Coupon* find(std::string_view code) const;
    // Where this customer's use of the coupon stands: unused if it was
    // never held, or its hold was released, or the code is unknown.
    [[nodiscard]] CouponUse use(std::string_view code, const CustomerId& customer) const;

    // Holds every one of the codes for the order, all or nothing. An order
    // with no coupons still gets an (empty) hold, so that commit and
    // release can be called for every order. Throws std::logic_error for an
    // order that already has a hold, or a code that is unknown or not
    // unused for this customer: the Pricer has refused those already, so
    // either is a bug in the caller. If it throws, nothing changed.
    void reserve(const OrderId& order, const CustomerId& customer, const std::vector<std::string>& codes);
    // The order is paid: each code it holds is used.
    void commit(const OrderId& order);
    // The order will not be paid: each code it holds is unused again.
    void release(const OrderId& order);
    // commit and release throw std::logic_error for an order with no hold:
    // a second commit or release is a bug in the caller.

private:
    // One customer's use of one coupon is keyed by both: the normalised
    // code and the customer.
    using UseKey = std::pair<std::string, CustomerId>;

    std::map<std::string, Coupon> coupons_;           // by normalised code
    std::map<UseKey, CouponUse> uses_;                // held or used only; no entry means unused
    std::map<OrderId, std::vector<UseKey>> holds_;    // per order, the uses it holds, until commit or release
};
// [/snippet:coupon-book]

}  // namespace shop
