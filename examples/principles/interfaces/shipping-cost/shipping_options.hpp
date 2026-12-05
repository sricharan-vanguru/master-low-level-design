#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "shipping_rate.hpp"

// [snippet:options]
// Owns every rate the shop offers, by name. Orders and quotes only borrow
// a rate for the length of a call.
// Each rate lives on the heap, owned by a std::unique_ptr inside the map,
// and is deleted when the ShippingOptions object is destroyed. Callers get
// plain references to the rates and never delete them.
class ShippingOptions {
public:
    // Throws std::invalid_argument if `rate` is null or the name is taken.
    // Both arguments are taken by value and moved into the map: the caller
    // writes options.add("post", std::make_unique<PostRate>()) and gives up
    // ownership of the new rate.
    void add(std::string name, std::unique_ptr<const ShippingRate> rate);

    // Throws std::out_of_range for an unknown name. The reference stays
    // valid as long as this ShippingOptions object exists.
    [[nodiscard]] const ShippingRate& find(std::string_view name) const;

    [[nodiscard]] std::vector<std::string> names() const;  // in name order

private:
    // std::less<> lets find() look up a std::string_view without a copy.
    // (With the default std::less<std::string>, the map would need a
    // std::string, so the name would be copied into one first.) A std::map
    // keeps its keys sorted, which is why names() comes out in name order.
    std::map<std::string, std::unique_ptr<const ShippingRate>, std::less<>> rates_;
};
// [/snippet:options]
