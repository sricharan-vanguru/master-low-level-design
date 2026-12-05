#include "pricing.hpp"

#include <algorithm>

// [snippet:rules]
// Each rule is the price minus its discount, and every discount is worked
// out by percent_of, so all three round the same way.

// Members: 10% off everything. 1999 cents: 1999 - 200 = 1799.
int member_price(const Item& item) { return item.price_cents - percent_of(item.price_cents, 10); }

// Students: 10% off books; anything else (the cafe) is full price.
int student_price(const Item& item) {
    if (item.category != Category::book) return item.price_cents;  // no discount
    return item.price_cents - percent_of(item.price_cents, 10);
}

// Staff: 25% off, but never more than 5.00 off one item. std::min picks
// the smaller of the two: the 25% discount, or the 500-cent cap. For the
// 4500-cent atlas, 25% is 1125, so the cap wins and the price is 4000.
int staff_price(const Item& item) {
    constexpr int max_off_cents = 500;
    return item.price_cents - std::min(percent_of(item.price_cents, 25), max_off_cents);
}

// Picks one rule per customer. There is a case for every Customer value
// and no `default:`, so if a new kind of customer is added, GCC and Clang
// warn (with -Wall) that this switch does not handle it.
int price_for(const Item& item, Customer customer) {
    switch (customer) {
        case Customer::regular: return item.price_cents;
        case Customer::member: return member_price(item);
        case Customer::student: return student_price(item);
        case Customer::staff: return staff_price(item);
    }
    return item.price_cents;  // not reached for valid enum values
}
// [/snippet:rules]

// [snippet:callers]
// Both ask price_for, so they cannot disagree: a change to a rule reaches
// the till and the receipt together.
int till_price(const Item& item, Customer customer) { return price_for(item, customer); }

// "novel 19.99 -> 17.99": the name, the full price, and the price to pay.
std::string receipt_line(const Item& item, Customer customer) {
    return item.name + " " + euros(item.price_cents) + " -> " + euros(price_for(item, customer));
}
// [/snippet:callers]
