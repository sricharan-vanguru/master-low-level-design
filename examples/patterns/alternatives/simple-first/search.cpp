#include "search.hpp"

#include <cstddef>
#include <stdexcept>
#include <utility>

void check(const SearchQuery& query) {
    if (query.limit < 1 || query.limit > 100) {
        throw std::invalid_argument{"search: limit must be 1 to 100"};
    }
    if (query.max_price_cents && *query.max_price_cents < 0) {
        throw std::invalid_argument{"search: maximum price must not be negative"};
    }
}

std::vector<Product> search(const std::vector<Product>& products, const SearchQuery& query) {
    check(query);
    std::vector<Product> found;
    for (const Product& product : products) {
        if (found.size() == static_cast<std::size_t>(query.limit)) {
            break;
        }
        const bool name_matches = product.name.find(query.text) != std::string::npos;
        const bool price_fits = !query.max_price_cents || product.price_cents <= *query.max_price_cents;
        if (name_matches && price_fits && (!query.in_stock_only || in_stock(product))) {
            found.push_back(product);
        }
    }
    return found;
}

namespace pattern {

SearchQueryBuilder& SearchQueryBuilder::text(std::string value) {
    query_.text = std::move(value);
    return *this;
}

SearchQueryBuilder& SearchQueryBuilder::max_price_cents(int cents) {
    query_.max_price_cents = cents;
    return *this;
}

SearchQueryBuilder& SearchQueryBuilder::in_stock_only(bool value) {
    query_.in_stock_only = value;
    return *this;
}

SearchQueryBuilder& SearchQueryBuilder::limit(int count) {
    query_.limit = count;
    return *this;
}

SearchQuery SearchQueryBuilder::build() const {
    check(query_);
    return query_;
}

}  // namespace pattern
