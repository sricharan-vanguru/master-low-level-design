#pragma once

#include <map>
#include <stdexcept>
#include <string>
#include <utility>

#include "ids.hpp"
#include "money.hpp"

namespace shop {

// [snippet:catalog]
// One thing the shop sells. A plain value: the catalog keeps a copy.
struct Product {
    Sku sku;
    std::string name;
    Money price;  // the price now; a cart does not keep a copy
};

// What the shop sells, at today's prices. Prices change while carts wait,
// which is why a cart holds SKUs and quantities, not prices.
// It owns its products, in a std::map keyed by SKU, so that a lookup is
// quick and each SKU appears once.
class Catalog {
public:
    // Throws std::invalid_argument for a SKU already added, an empty name,
    // or a price that is not positive.
    void add(Product product) {
        if (product.name.empty() || product.price <= Money{}) {
            throw std::invalid_argument("a product needs a name and a positive price");
        }
        const Sku sku = product.sku;  // a copy: product is moved from on the next line
        // emplace returns a pair; .second is false when the SKU was already
        // a key, and then the map is unchanged.
        if (!products_.emplace(sku, std::move(product)).second) {
            throw std::invalid_argument("already in the catalog: " + sku.str());
        }
    }
    // Throws std::invalid_argument for an unknown SKU or a price that is
    // not positive.
    void set_price(const Sku& sku, Money price) {
        if (price <= Money{}) throw std::invalid_argument("a price must be positive");
        at(sku).price = price;
    }
    // The product is no longer sold. Carts that hold it keep their line.
    // An unknown SKU is not an error: erase then removes nothing.
    void remove(const Sku& sku) { products_.erase(sku); }

    // The product, or nullptr if the shop does not sell it (any more). The
    // pointer is to the catalog's own copy, which the map owns: read it
    // now and do not keep it, because a later remove destroys that product.
    [[nodiscard]] const Product* find(const Sku& sku) const {
        const auto found = products_.find(sku);
        // A map's find returns end() when the key is missing; found->second
        // is the Product stored under the key.
        return found == products_.end() ? nullptr : &found->second;
    }

private:
    // Like find, but for changing a product, and an unknown SKU throws.
    Product& at(const Sku& sku) {
        const auto found = products_.find(sku);
        if (found == products_.end()) throw std::invalid_argument("not in the catalog: " + sku.str());
        return found->second;
    }

    std::map<Sku, Product> products_;
};
// [/snippet:catalog]

}  // namespace shop
