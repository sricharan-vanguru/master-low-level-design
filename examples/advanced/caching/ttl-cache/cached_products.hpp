#pragma once

#include "clock.hpp"
#include "products.hpp"
#include "ttl_cache.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace shop {

// [snippet:cached-products]
// A caching proxy: the same interface as the source, in front of it.
//   Reads are read-through: a miss loads from the source and keeps the
//   product for the time to live, so a product may be up to that old.
//   Writes go to the source first, then remove the cached copy, so the
//   next read loads the new product. A change made to the source
//   directly, not through this object, is seen once the copy expires.
//   "Not found" is not cached: every read of a missing sku reaches the
//   source.
// Thread safety: not safe. Lifetime: the source and the clock must
// outlive this object.
class CachedProducts final : public ProductSource {
public:
    // Throws std::invalid_argument for a capacity of 0 or a time to live
    // that is not positive (the TtlCache inside makes that check).
    // `source` is the real source to read through; it is kept by address.
    CachedProducts(ProductSource& source, std::size_t capacity, std::chrono::milliseconds ttl,
                   const cache::Clock& clock);

    // The same two functions as every ProductSource; `override` makes the
    // compiler check that they really replace the interface's versions.
    [[nodiscard]] std::optional<Product> find(const std::string& sku) override;
    void save(const Product& product) override;

    [[nodiscard]] cache::CacheStats stats() const noexcept { return cache_.stats(); }

private:
    ProductSource* source_;  // not owned: the real source, read on a miss
    // Owned by value: sku to a copy of the product, with a time to live.
    cache::TtlCache<std::string, Product> cache_;
    std::uint64_t saves_ = 0;  // counts saves, to notice one made during a load
};
// [/snippet:cached-products]

}  // namespace shop
