#pragma once

#include <vector>

#include "parcel.hpp"

// [snippet:before]
// Before: the way an order is shipped is chosen by its class. Each
// combination of carrier, destination, and offer is another subclass.
// This is the flawed design. Where it goes wrong: the shipping choice is
// baked into the object's type when it is created, so it cannot change
// later, and every new carrier, destination, or offer multiplies the
// number of classes.
namespace before {

// The base class doubles as "standard post, at home". It holds the items
// and the totals, and shipping_cents() is virtual so each subclass can
// replace the price rule. total_cents() calls shipping_cents(), so it uses
// whichever subclass's version the object really is.
class Order {  // standard post, at home
public:
    // A virtual destructor, because the program handles these objects
    // through Order* pointers; it makes destroying through a base pointer
    // safe.
    virtual ~Order() = default;
    // Copies the item into the list. Unlike the new design, it checks
    // nothing: a quantity of 0 or a negative price is accepted.
    void add(const Item& item) { items_.push_back(item); }
    [[nodiscard]] int goods_cents() const;
    [[nodiscard]] int weight_grams() const;
    // Standard post at home: 4.50, plus 1.50 per started kg above 2 kg.
    [[nodiscard]] virtual int shipping_cents() const;
    [[nodiscard]] int total_cents() const { return goods_cents() + shipping_cents(); }

protected:
    // `protected`: hidden from callers, but open to every subclass.
    std::vector<Item> items_;  // every subclass can read and change this
};

class ExpressOrder : public Order {  // courier, at home
public:
    [[nodiscard]] int shipping_cents() const override;
};

class InternationalOrder : public Order {  // standard post, abroad
public:
    [[nodiscard]] int shipping_cents() const override;
};

// Derives from ExpressOrder, not Order, to reuse the courier price. A
// "free courier abroad" class would have to pick a parent the same way.
class InternationalExpressOrder : public ExpressOrder {  // courier, abroad
public:
    [[nodiscard]] int shipping_cents() const override;
};

// The offer exists only for post at home, simply because no other
// "free" subclass was written.
class FreeShippingOrder : public Order {  // standard post, at home, free from 50.00
public:
    [[nodiscard]] int shipping_cents() const override;
};

}  // namespace before
// [/snippet:before]
