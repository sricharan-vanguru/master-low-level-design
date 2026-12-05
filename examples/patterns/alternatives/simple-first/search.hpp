#pragma once

#include <optional>
#include <string>
#include <vector>

#include "product.hpp"

// [snippet:query]
// A product search. Every member has a default, so a caller names only
// what it needs: SearchQuery{.text = "lamp", .in_stock_only = true}.
// Those `.name = value` parts are C++20 designated initializers; the
// names must come in the order the members are declared below, and any
// member not named keeps its default. A struct has no constructor to
// check its members, so the checking is done by check() instead.
struct SearchQuery {
    std::string text = {};                    // part of the name; empty matches every product
    // std::optional<int> either holds a price or holds nothing. `= {}`
    // starts it empty, which here means "no price limit", with no magic
    // value such as -1 standing in for "none".
    std::optional<int> max_price_cents = {};  // no maximum when empty
    bool in_stock_only = false;
    int limit = 20;  // 1 to 100 results

    // Equal when all four members are equal; the tests and main use it to
    // check that the Builder produces the very same query.
    bool operator==(const SearchQuery&) const = default;
};

// Throws std::invalid_argument if the limit is outside 1 to 100 or the
// maximum price is negative.
void check(const SearchQuery& query);

// Checks the query, then returns the matching products in the order
// given, at most query.limit of them. A product matches when its name
// contains `text`, its price is at most the maximum (if there is one),
// and, if in_stock_only is set, it is in stock. The results are copies.
// Throws what check throws, before looking at any product.
std::vector<Product> search(const std::vector<Product>& products, const SearchQuery& query);
// [/snippet:query]

namespace pattern {

// [snippet:builder-pattern]
// A Builder for the same query: one setter per member, then build().
// Each setter stores its value in query_ and returns the builder itself
// (a reference to *this), so calls can be chained on one line:
// SearchQueryBuilder{}.text("lamp").max_price_cents(2500).build().
// Members that no setter touches keep the SearchQuery defaults.
class SearchQueryBuilder {
public:
    // Takes the string by value and moves it into query_.
    SearchQueryBuilder& text(std::string value);
    SearchQueryBuilder& max_price_cents(int cents);
    // `= true` is a default argument: in_stock_only() means "yes".
    SearchQueryBuilder& in_stock_only(bool value = true);
    SearchQueryBuilder& limit(int count);

    // Returns a copy of the finished query; the setters themselves accept
    // any value, so this is where the builder catches a bad one.
    SearchQuery build() const;  // calls check, so a bad query is refused here

private:
    SearchQuery query_;  // the query being filled in, starting at the defaults
};
// [/snippet:builder-pattern]

}  // namespace pattern
