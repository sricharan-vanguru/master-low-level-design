#include "order.hpp"

#include <stdexcept>
#include <utility>

// [snippet:after-impl]
// The points rule, in one place: 20 points for a premium member, else 10.
void Membership::award_for_order() { points_ += premium_ ? 20 : 10; }

// `home` is moved into home_ (its strings are taken over, not copied
// again); the small Membership is copied.
Customer::Customer(Address home, Membership membership)
    : home_{std::move(home)}, membership_{membership} {}

// A gift address can be set or changed only before the order ships. The
// check comes first, so a refused call changes nothing.
void Order::ship_to(Address address) {
    if (shipped_) throw std::logic_error("order already shipped");
    gift_address_ = std::move(address);
}

// "If there is a gift address, that one; otherwise the customer's home."
// An optional converts to true when it holds a value, and *gift_address_
// is the Address inside it. Both choices are existing objects, so this
// returns a reference to one of them, not a copy.
const Address& Order::delivery_address() const {
    return gift_address_ ? *gift_address_ : customer_.home();
}

// The "once" rule lives here: a second call throws before anything
// changes, so the points cannot be awarded twice. The order tells its
// customer, and the customer tells its membership: each object talks only
// to the one it holds.
void Order::mark_shipped() {
    if (shipped_) throw std::logic_error("order already shipped");
    shipped_ = true;
    customer_.record_shipped_order();
}

// Talks only to `order`. Shipping comes first, so a repeated dispatch
// throws before any label is made. `to` refers to the gift address or the
// customer's home, both of which outlive this function. The braces build
// the returned Label field by field, copying the address strings into it.
Label dispatch(Order& order) {
    order.mark_shipped();  // throws before a second label is made
    const Address& to = order.delivery_address();
    return {to.name, to.street, to.postcode, to.country, order.priority()};
}
// [/snippet:after-impl]
