#pragma once

#include <optional>

#include "address.hpp"

// [snippet:after]
// After: each class answers questions about itself and does the work its
// own data is needed for. Nobody hands out a part to be changed.
// Owns the points rule now. There is no add_points: the only way to gain
// points is award_for_order, so no caller can invent its own amount.
class Membership {
public:
    explicit Membership(bool premium) : premium_{premium} {}
    [[nodiscard]] bool is_premium() const { return premium_; }
    [[nodiscard]] int points() const { return points_; }
    void award_for_order();  // the points rule: 10, or 20 for premium members

private:
    bool premium_;
    int points_ = 0;
};

// The customer answers for its membership instead of handing it out. The
// three one-line functions forward to membership_, so callers never learn
// that a Membership object exists.
class Customer {
public:
    Customer(Address home, Membership membership);
    [[nodiscard]] const Address& home() const { return home_; }
    [[nodiscard]] bool is_premium() const { return membership_.is_premium(); }
    [[nodiscard]] int points() const { return membership_.points(); }
    void record_shipped_order() { membership_.award_for_order(); }

private:
    Address home_;
    Membership membership_;
};

// The order answers the questions the dispatcher has (where to? priority?)
// and does the shipping work itself. It no longer hands out its customer.
class Order {
public:
    // Keeps a reference to `customer`: the Customer must outlive the Order.
    Order(int number, Customer& customer) : number_{number}, customer_{customer} {}

    // A gift: deliver to someone else. Throws std::logic_error once shipped.
    void ship_to(Address address);

    [[nodiscard]] int number() const { return number_; }
    [[nodiscard]] const Address& delivery_address() const;  // the gift address, or the customer's home
    [[nodiscard]] bool priority() const { return customer_.is_premium(); }
    [[nodiscard]] bool shipped() const { return shipped_; }

    // Throws std::logic_error if already shipped, so points are awarded once.
    void mark_shipped();

private:
    int number_;
    Customer& customer_;  // not owned; the customer list outlives orders
    std::optional<Address> gift_address_;  // empty unless ship_to was called
    bool shipped_ = false;
};

// Talks only to the order it is given, and reads the Address value it gets back.
[[nodiscard]] Label dispatch(Order& order);
// [/snippet:after]
