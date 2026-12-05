#include "order.hpp"

#include <utility>

namespace kiosk {

// [snippet:price-line]
// Each check returns early with its own reason, in the order a person
// would notice the mistake: the drink, then its size, its options, and
// how many. Only a request that passes them all is priced.
LineResult price_line(const Menu& menu, const LineRequest& request) {
    const MenuItem* item = menu.find(request.item_id);
    if (item == nullptr) {
        return Rejection{Problem::unknown_item, "no item '" + request.item_id + "' on the menu"};
    }
    // find returns an iterator to the size's price, or end() if it is not sold.
    const auto size_price = item->prices.find(request.size);
    if (size_price == item->prices.end()) {
        return Rejection{Problem::size_not_offered,
                         item->name + " is not sold in " + std::string(to_string(request.size))};
    }
    for (const Option option : request.options) {
        if (!item->options.contains(option)) {
            return Rejection{Problem::option_not_allowed,
                             item->name + " cannot have " + std::string(to_string(option))};
        }
    }
    if (request.quantity < 1 || request.quantity > max_quantity_per_line) {
        return Rejection{Problem::quantity_out_of_range,
                         "a line has 1 to " + std::to_string(max_quantity_per_line) + " drinks"};
    }
    // size_price->second is the price stored for that size.
    Money unit_price = size_price->second;
    for (const Option option : request.options) unit_price += menu.price_of(option);
    return OrderLine{request, item->name, unit_price, unit_price * request.quantity};
}
// [/snippet:price-line]

// [snippet:order-add]
std::optional<Rejection> Order::add(const Menu& menu, const LineRequest& request) {
    LineResult result = price_line(menu, request);
    // get_if gives a pointer to the Rejection if that is what the variant
    // holds, and nullptr otherwise.
    if (const auto* rejection = std::get_if<Rejection>(&result)) return *rejection;
    if (drink_count() + request.quantity > max_drinks_per_order) {
        return Rejection{Problem::order_too_large,
                         "an order holds at most " + std::to_string(max_drinks_per_order) +
                             " drinks"};
    }
    // Only now is the order changed, so every refusal above leaves it as it was.
    lines_.push_back(std::get<OrderLine>(std::move(result)));
    return std::nullopt;
}
// [/snippet:order-add]

int Order::drink_count() const {
    int count = 0;
    for (const OrderLine& line : lines_) count += line.request.quantity;
    return count;
}

Money Order::subtotal() const {
    Money sum;
    for (const OrderLine& line : lines_) sum += line.line_total;
    return sum;
}

}  // namespace kiosk
