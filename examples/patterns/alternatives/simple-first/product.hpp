#pragma once

#include <string>
#include <vector>

// [snippet:product]
// One product in the shop. A plain value: four public members and no
// rules to protect, so it is a struct with no constructor. A caller makes
// one with a brace list in member order, {"kettle", 2999, 4, 3}, and any
// member left out keeps the default written after its `=`. Money is in
// whole cents (2999 is 29.99), so no rounding error can creep in.
struct Product {
    std::string name;
    int price_cents = 0;
    int rating = 0;  // 1 to 5 stars
    int stock = 0;   // units on the shelf

    // `= default` asks the compiler to write ==: two products are equal
    // when every member is equal. main and the tests use it, through the
    // vector ==, to check that two sorted lists match product by product.
    bool operator==(const Product&) const = default;
};

// True when at least one unit is on the shelf. A free function rather than
// a member, because it needs only public data. `inline` lets the body sit
// in a header that several .cpp files include without a link error.
inline bool in_stock(const Product& product) { return product.stock > 0; }

// The products' names, joined with ", ", in the order given.
std::string names(const std::vector<Product>& products);
// [/snippet:product]
