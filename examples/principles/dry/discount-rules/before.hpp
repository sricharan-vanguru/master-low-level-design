#pragma once

#include <string>

#include "shop.hpp"

// [snippet:duplicated]
// Before, problem 1: the same rule written twice. The till and the receipt
// were written by different people, and each works out the member price.
namespace before {

// `inline` lets a function be defined in a header that several files
// include. All prices are whole cents in an int: 1999 means 19.99.

// The till's version of "10% off". cents / 10 is integer division, which
// throws away any remainder, so it rounds the DISCOUNT down: for 1999
// cents the discount is 199 (not 199.9), and the price is 1800, or 18.00.
inline int till_member_price(int cents) { return cents - cents / 10; }

// The receipt's version, for the line "novel 19.99 -> 17.99".
inline std::string receipt_member_line(const Item& item) {
    // Multiplying first, then dividing, rounds the PRICE down instead:
    // 1999 * 90 is 179910, and 179910 / 100 is 1799 (the .1 is dropped).
    // So the receipt says 17.99 while the till charges 18.00.
    const int member_cents = item.price_cents * 90 / 100;  // also "10% off"
    // euros (from shop.hpp) turns cents into text: 1999 becomes "19.99".
    return item.name + " " + euros(item.price_cents) + " -> " + euros(member_cents);
}
// [/snippet:duplicated]

// [snippet:wrong-abstraction]
// Before, problem 2: once, every discount was "10% off", so they were merged
// into one function. Each later change added a parameter to it.
// cap_cents < 0 means "no cap".
// Returns the discount in cents (not the price). Each parameter was added
// for one rule: books_only for students, cap_cents for staff, percent for
// whichever rule changed its number. The customer is only used to say
// "regular customers get nothing"; the real differences between the rules
// are in the arguments each caller passes.
inline int discount_cents(const Item& item, Customer customer, bool books_only, int percent,
                          int cap_cents) {
    if (customer == Customer::regular) return 0;
    if (books_only && item.category != Category::book) return 0;  // the student rule
    int off = item.price_cents * percent / 100;  // rounds the discount down
    if (cap_cents >= 0 && off > cap_cents) off = cap_cents;  // the staff rule's cap
    return off;
}

// Chooses the rule for each kind of customer, by passing a different mix
// of flags to the shared function. To understand the student rule, a
// reader must decode `true, 10, -1`: books only, 10%, and -1 for "no cap".
inline int price_for(const Item& item, Customer customer) {
    switch (customer) {
        case Customer::regular: return item.price_cents;
        case Customer::member: return item.price_cents - discount_cents(item, customer, false, 10, -1);
        case Customer::student: return item.price_cents - discount_cents(item, customer, true, 10, -1);
        case Customer::staff: return item.price_cents - discount_cents(item, customer, false, 25, 500);
    }
    return item.price_cents;
}

}  // namespace before
// [/snippet:wrong-abstraction]
