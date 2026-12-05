#include "stock.hpp"

#include <algorithm>
#include <stdexcept>

namespace pattern {

InStockIterator::InStockIterator(const std::vector<Product>& products) : products_{&products} {
    skip_out_of_stock();
}

bool InStockIterator::has_next() const { return index_ < products_->size(); }

const Product& InStockIterator::next() {
    if (!has_next()) {
        throw std::out_of_range{"InStockIterator: no more products"};
    }
    const Product& product = (*products_)[index_];
    ++index_;
    skip_out_of_stock();
    return product;
}

void InStockIterator::skip_out_of_stock() {
    while (index_ < products_->size() && !in_stock((*products_)[index_])) {
        ++index_;
    }
}

// [snippet:iterator-pattern-use]
// Joins the names of the in-stock products with ", ". Every use of the
// iterator has the same hand-written shape: make it, ask has_next(),
// call next(). No standard algorithm accepts that shape.
std::string names_in_stock(const std::vector<Product>& products) {
    std::string names;
    InStockIterator it{products};  // already standing on the first in-stock product
    while (it.has_next()) {
        // Put ", " before every name except the first: the string is empty
        // only until the first name is added.
        if (!names.empty()) {
            names += ", ";
        }
        names += it.next().name;  // next() hands out a product and moves past it
    }
    return names;
}

// Counts the in-stock products. The for loop's three parts are: make the
// iterator, keep going while has_next(), and step with next(). The product
// next() returns is not needed here, so the loop just throws it away.
std::size_t count_in_stock(const std::vector<Product>& products) {
    std::size_t count = 0;
    for (InStockIterator it{products}; it.has_next(); it.next()) {
        ++count;
    }
    return count;
}
// [/snippet:iterator-pattern-use]

}  // namespace pattern

// [snippet:iterator-simple]
// The same two functions with what std::vector already offers. These are
// outside namespace pattern, so main can call both versions and compare.
std::string names_in_stock(const std::vector<Product>& products) {
    std::string names;
    // Range-for: visit every product in order. `const Product&` reads each
    // one in place, without copying it.
    for (const Product& product : products) {
        if (in_stock(product)) {
            // `?:` picks "" for the first name and ", " for the rest; adding
            // the std::string name to it gives one string, which is appended.
            names += (names.empty() ? "" : ", ") + product.name;
        }
    }
    return names;
}

// std::ranges::count_if calls in_stock on each product and counts the
// trues. The function itself is passed, by name, as the test to apply.
// count_if returns a signed count, so static_cast converts it to the
// std::size_t this function promises; a count is never negative.
std::size_t count_in_stock(const std::vector<Product>& products) {
    return static_cast<std::size_t>(std::ranges::count_if(products, in_stock));
}
// [/snippet:iterator-simple]
