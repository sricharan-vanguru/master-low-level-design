#pragma once

#include <map>
#include <optional>
#include <string>

namespace shop {

struct Product {
    std::string sku;
    std::string name;
    long long price_cents = 0;

    friend bool operator==(const Product&, const Product&) = default;
};

// [snippet:source]
// Where products come from. In the shop this is the database: the
// source of truth, and slow to read. An interface, like Clock: the
// virtual functions ending in `= 0` have no body here, and each kind of
// source (the in-memory store, the caching proxy, the test fakes)
// supplies its own. Callers hold a ProductSource& and cannot tell which
// kind they have.
class ProductSource {
public:
    virtual ~ProductSource() = default;

    // nullopt if there is no product with this sku. Not const: a source
    // may change itself while reading, as the store counts its reads and
    // the proxy fills its cache.
    [[nodiscard]] virtual std::optional<Product> find(const std::string& sku) = 0;
    // Creates the product, or replaces the one with the same sku.
    virtual void save(const Product& product) = 0;

protected:
    // Protected so a ProductSource& cannot be copied by accident, which
    // would slice off the derived part; derived classes can still copy.
    ProductSource() = default;
    ProductSource(const ProductSource&) = default;
    ProductSource& operator=(const ProductSource&) = default;
};
// [/snippet:source]

// Stands in for the database in the demo and the tests, and counts how
// often it is read. Thread safety: not safe.
class InMemoryStore final : public ProductSource {
public:
    [[nodiscard]] std::optional<Product> find(const std::string& sku) override;
    void save(const Product& product) override;

    [[nodiscard]] int reads() const noexcept { return reads_; }

private:
    std::map<std::string, Product> rows_;
    int reads_ = 0;
};

}  // namespace shop
