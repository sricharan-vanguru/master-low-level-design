#pragma once

#include <compare>
#include <stdexcept>
#include <string>
#include <utility>

namespace shop {

// [snippet:ids]
// One type per kind of id, so that an order id cannot be passed where a
// product's SKU is expected. Each is a non-empty string; Tag only makes
// the types different.
// How: Id<SkuTag> and Id<OrderTag> are two separate classes made from one
// template, so mixing them up is a compile error. The tags are never
// defined or used for anything else; `struct SkuTag` inside the angle
// brackets below just names a new, empty type.
template <typename Tag>
class Id {
public:
    // explicit: a plain string does not turn into an id by accident; write
    // Sku("tea-500g"). Throws std::invalid_argument for an empty string.
    explicit Id(std::string value) : value_(std::move(value)) {
        if (value_.empty()) throw std::invalid_argument("an id cannot be empty");
    }

    [[nodiscard]] const std::string& str() const noexcept { return value_; }

    // Compares the strings. This also gives ==, and the < that lets an id
    // be the key of a std::map.
    friend auto operator<=>(const Id&, const Id&) = default;

private:
    std::string value_;
};

using Sku = Id<struct SkuTag>;                // a product, such as "tea-500g"
using CustomerId = Id<struct CustomerTag>;    // a signed-in customer
using OrderId = Id<struct OrderTag>;          // made by Checkout: "order-1001"
using RequestKey = Id<struct RequestKeyTag>;  // made by the checkout page, once per attempt to order
// [/snippet:ids]

}  // namespace shop
