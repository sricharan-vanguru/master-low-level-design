#include "sorting.hpp"

#include <algorithm>

namespace pattern {

bool CheapestFirst::before(const Product& a, const Product& b) const { return a.price_cents < b.price_cents; }

bool BestRatedThenCheapest::before(const Product& a, const Product& b) const {
    if (a.rating != b.rating) {
        return a.rating > b.rating;
    }
    return a.price_cents < b.price_cents;
}

// [snippet:sort-pattern-impl]
void sort_products(std::vector<Product>& products, const ProductOrder& order) {
    // The algorithm already takes the varying step; the class only wraps it.
    // std::stable_sort reorders the whole vector, from begin() to end(),
    // asking the comparison "does the first product go before the
    // second?" as often as it needs.
    // "Stable" means two products the order calls equal (neither goes
    // before the other) keep the order they had. The lambda captures
    // `order` by reference ([&order]), so no copy of the strategy is
    // made, and simply forwards each question to `order.before(a, b)`.
    std::stable_sort(products.begin(), products.end(),
                     [&order](const Product& a, const Product& b) { return order.before(a, b); });
}
// [/snippet:sort-pattern-impl]

}  // namespace pattern
