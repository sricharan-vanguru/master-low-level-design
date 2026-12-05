#include "menu.hpp"

#include <stdexcept>
#include <utility>

namespace kiosk {

std::string_view to_string(Size size) {
    switch (size) {
        case Size::small: return "small";
        case Size::medium: return "medium";
        case Size::large: return "large";
    }
    return "?";  // not reached
}

std::string_view to_string(Option option) {
    switch (option) {
        case Option::oat_milk: return "oat milk";
        case Option::extra_shot: return "extra shot";
        case Option::vanilla_syrup: return "vanilla syrup";
        case Option::caramel_syrup: return "caramel syrup";
    }
    return "?";  // not reached
}

// The items and prices are taken by value and moved into the members: the
// Menu owns its own copy, so nothing the caller does later can change it.
Menu::Menu(std::vector<MenuItem> items, std::map<Option, Money> option_prices)
    : items_(std::move(items)), option_prices_(std::move(option_prices)) {
    if (items_.empty()) throw std::invalid_argument("a menu needs at least one item");
    for (const auto& [option, price] : option_prices_) {
        if (price < Money{} || price > max_price) {
            throw std::invalid_argument("bad price for " + std::string(to_string(option)));
        }
    }
    std::set<std::string> seen;
    for (const MenuItem& item : items_) {
        if (item.id.empty() || item.name.empty()) {
            throw std::invalid_argument("an item needs an id and a name");
        }
        // insert returns a pair; .second is false when the id was already in the set.
        if (!seen.insert(item.id).second) throw std::invalid_argument("repeated id " + item.id);
        if (item.prices.empty()) throw std::invalid_argument(item.id + " has no sizes");
        for (const auto& [size, price] : item.prices) {
            if (price <= Money{} || price > max_price) {
                throw std::invalid_argument("bad price for " + item.id);
            }
        }
        for (const Option option : item.options) {
            if (!option_prices_.contains(option)) {
                throw std::invalid_argument(std::string(to_string(option)) + " has no price");
            }
        }
    }
}

const MenuItem* Menu::find(std::string_view id) const {
    for (const MenuItem& item : items_) {
        if (item.id == id) return &item;
    }
    return nullptr;
}

}  // namespace kiosk
