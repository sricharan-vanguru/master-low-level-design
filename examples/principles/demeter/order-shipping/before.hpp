#pragma once

#include <optional>
#include <utility>

#include "address.hpp"

// [snippet:before]
// Before: every class hands out its parts, and the dispatcher reaches
// through them.
namespace before {

// A customer's loyalty membership: premium or not, and a points balance.
// add_points adds whatever it is given, so the points rule (10, or 20 for
// premium) is not here: each caller must know it and apply it.
class Membership {
public:
    explicit Membership(bool premium) : premium_{premium} {}
    [[nodiscard]] bool is_premium() const { return premium_; }
    [[nodiscard]] int points() const { return points_; }
    void add_points(int points) { points_ += points; }

private:
    bool premium_;
    int points_ = 0;
};

// A customer has a home address and a membership. The constructor takes
// both by value: `home` is moved into home_ (its strings are taken over,
// not copied again), and the small Membership is copied.
class Customer {
public:
    Customer(Address home, Membership membership)
        : home_{std::move(home)}, membership_{membership} {}
    [[nodiscard]] const Address& home() const { return home_; }
    // Hands out a non-const reference to the customer's own membership, so
    // any caller can change its points directly. This is the open door the
    // dispatcher reaches through.
    [[nodiscard]] Membership& membership() { return membership_; }

private:
    Address home_;
    Membership membership_;
};

// An order refers to the customer who placed it. It hands that customer
// out to anyone who asks (customer()).
class Order {
public:
    Order(int number, Customer& customer) : number_{number}, customer_{customer} {}
    [[nodiscard]] int number() const { return number_; }
    [[nodiscard]] Customer& customer() { return customer_; }
    // Added later by the order team, for gifts. It stores the address in
    // the optional, but Order has no function that reads it back, so
    // nothing ever uses it.
    void ship_to(Address address) { gift_address_ = std::move(address); }
    // Records the fact only. It does not refuse a second call, and it does
    // not award points.
    void mark_shipped() { shipped_ = true; }

private:
    int number_;
    Customer& customer_;  // not owned; the customer list outlives orders
    std::optional<Address> gift_address_;
    bool shipped_ = false;
};

// The dispatcher: builds the parcel label and awards loyalty points. It
// reaches through the order to the customer, and through the customer to
// the membership, so it depends on how all three classes are built.
inline Label dispatch(Order& order) {
    // Bug 1: the address comes from the customer's home, never from the
    // order. So a gift set with ship_to still goes to the buyer.
    const Address& to = order.customer().home();
    // Fills the Label's fields in the order they are declared: to, street,
    // postcode, country, then priority (true for a premium member).
    Label label{to.name, to.street, to.postcode, to.country,
                order.customer().membership().is_premium()};
    // The points rule lives here, in the dispatcher: 20 for premium, else 10.
    // Bug 2: nothing checks whether the order has already shipped, so
    // calling dispatch twice (a jammed printer) awards the points twice.
    Membership& membership = order.customer().membership();
    membership.add_points(membership.is_premium() ? 20 : 10);
    order.mark_shipped();
    return label;
}

}  // namespace before
// [/snippet:before]
