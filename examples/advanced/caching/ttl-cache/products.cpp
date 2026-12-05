#include "products.hpp"

namespace shop {

std::optional<Product> InMemoryStore::find(const std::string& sku) {
    ++reads_;
    const auto found = rows_.find(sku);
    if (found == rows_.end()) {
        return std::nullopt;
    }
    return found->second;
}

void InMemoryStore::save(const Product& product) {
    rows_.insert_or_assign(product.sku, product);
}

}  // namespace shop
