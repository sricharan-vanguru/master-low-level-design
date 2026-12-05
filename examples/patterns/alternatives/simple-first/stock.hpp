#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "product.hpp"

namespace pattern {

// [snippet:iterator-pattern]
// An Iterator written the way some other languages do it: it walks the
// products that are in stock and skips the rest.
// The idea: index_ always points at the next in-stock product to hand
// out, or at the end of the vector when there are none left. Every step
// that moves index_ forward then skips past out-of-stock products, so
// has_next() only has to compare index_ with the size.
class InStockIterator {
public:
    // Borrows products, which must outlive the iterator and not change while it is used.
    // `explicit` stops a vector from silently turning into an iterator.
    // The constructor already skips any out-of-stock products at the front.
    explicit InStockIterator(const std::vector<Product>& products);

    // True while there is another in-stock product to hand out.
    bool has_next() const;
    // Hands out the current in-stock product, then moves past it. The
    // reference points into the borrowed vector, not into the iterator.
    const Product& next();  // throws std::out_of_range when has_next() is false

private:
    // Moves index_ forward until it reaches an in-stock product or the end.
    void skip_out_of_stock();

    // A pointer, not a reference member, so the class stays assignable;
    // it is only borrowed, so the iterator never deletes it.
    const std::vector<Product>* products_;  // never null
    std::size_t index_ = 0;  // position of the next product to look at
};

// The names of the in-stock products, joined with ", ", and how many
// there are, both written with the iterator above.
std::string names_in_stock(const std::vector<Product>& products);
std::size_t count_in_stock(const std::vector<Product>& products);
// [/snippet:iterator-pattern]

}  // namespace pattern

std::string names_in_stock(const std::vector<Product>& products);
std::size_t count_in_stock(const std::vector<Product>& products);
