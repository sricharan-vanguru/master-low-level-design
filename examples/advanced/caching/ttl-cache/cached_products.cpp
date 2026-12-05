#include "cached_products.hpp"

namespace shop {

CachedProducts::CachedProducts(ProductSource& source, std::size_t capacity,
                               std::chrono::milliseconds ttl, const cache::Clock& clock)
    : source_(&source), cache_(capacity, ttl, clock) {}

// [snippet:find]
// Read-through: answer from the cache if it can, otherwise load from the
// source, keep a found product for later, and return what was loaded.
// Returns nullopt if the source has no such product. If the source
// throws, the exception passes to the caller and nothing is put in the
// cache (the get before it may already have removed an expired copy).
std::optional<Product> CachedProducts::find(const std::string& sku) {
    // `cached` is declared inside the condition and holds the cache's
    // answer; the condition is true when that optional holds a product.
    if (std::optional<Product> cached = cache_.get(sku)) {
        return cached;  // a hit: the source is not asked
    }
    // Remember how many saves there had been before the slow load starts.
    const std::uint64_t saves_before = saves_;
    std::optional<Product> loaded = source_->find(sku);  // the slow part
    // A save that ran while we were loading may have replaced the product
    // after we read it. Keeping what we read would serve the old product
    // for a whole time to live, so keep it only if no save happened.
    // (This object is single threaded, so here that can only happen if
    // the source calls back into it; the race test does exactly that.)
    // `loaded &&`: a missing product is never cached. *loaded is the
    // Product inside the optional; put stores its own copy of it.
    if (loaded && saves_ == saves_before) {
        cache_.put(sku, *loaded);
    }
    return loaded;
}
// [/snippet:find]

// [snippet:save]
// Write-then-invalidate. The source gets the new product first; then the
// save is counted, for find's check above, and the cached copy is
// dropped, so the next find loads the new product. invalidate's true or
// false result is not needed here.
void CachedProducts::save(const Product& product) {
    source_->save(product);  // if this throws, nothing changed and the cached copy is still right
    ++saves_;
    cache_.invalidate(product.sku);  // after the write, never before it
}
// [/snippet:save]

}  // namespace shop
