#pragma once

#include <vector>

#include "product.hpp"

namespace pattern {

// [snippet:sort-pattern]
// A Strategy for ordering products: one interface, one class per order.
// The interface has a single question, `before(a, b)`: "should the first
// product come before the second?". A sort needs only that one answer.
class ProductOrder {
public:
    // Virtual, so that deleting a derived order through a pointer to
    // ProductOrder (as a std::unique_ptr<ProductOrder> does) runs the
    // derived class's destructor too.
    virtual ~ProductOrder() = default;
    // `= 0` makes this pure virtual: ProductOrder has no answer of its own,
    // and every concrete order must supply one. It must be a strict "less
    // than": before(a, a) is false, as a sort requires.
    virtual bool before(const Product& a, const Product& b) const = 0;
};

// Lower price first. `final` says no class may derive from this one.
class CheapestFirst final : public ProductOrder {
public:
    bool before(const Product& a, const Product& b) const override;
};

// Higher rating first; between two products with the same rating, the
// cheaper one first.
class BestRatedThenCheapest final : public ProductOrder {
public:
    bool before(const Product& a, const Product& b) const override;
};

// Sorts in the given order; products that tie keep their relative order.
// `products` is changed in place (a non-const reference); `order` is only
// read, so any ProductOrder, including a temporary such as
// BestRatedThenCheapest{}, can be passed.
void sort_products(std::vector<Product>& products, const ProductOrder& order);
// [/snippet:sort-pattern]

}  // namespace pattern
