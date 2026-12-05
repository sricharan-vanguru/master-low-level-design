#include "shipping_options.hpp"

#include <stdexcept>
#include <utility>

void ShippingOptions::add(std::string name, std::unique_ptr<const ShippingRate> rate) {
    if (!rate) throw std::invalid_argument("a shipping option needs a rate");
    if (rates_.contains(name)) throw std::invalid_argument("shipping option already exists: " + name);
    rates_.emplace(std::move(name), std::move(rate));
}

const ShippingRate& ShippingOptions::find(std::string_view name) const {
    const auto it = rates_.find(name);
    if (it == rates_.end()) throw std::out_of_range("no shipping option: " + std::string(name));
    return *it->second;
}

std::vector<std::string> ShippingOptions::names() const {
    std::vector<std::string> result;
    for (const auto& [name, rate] : rates_) result.push_back(name);
    return result;
}
