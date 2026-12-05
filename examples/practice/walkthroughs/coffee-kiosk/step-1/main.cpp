// PRC-09 step 1 demo: a customer builds an order on the kiosk (three lines
// accepted, four refused), places it, and the bar moves it to collected.
// On the way: an empty order, a skipped step, a second collection, and an
// unknown order number are refused.

#include <iostream>
#include <string>
#include <utility>
#include <variant>

#include "menu.hpp"
#include "order.hpp"
#include "order_queue.hpp"

using namespace kiosk;

namespace {

Menu shop_menu() {
    return Menu(
        {
            {"espresso", "Espresso", {{Size::small, cents(250)}}, {Option::extra_shot}},
            {"latte",
             "Latte",
             {{Size::small, cents(350)}, {Size::medium, cents(400)}, {Size::large, cents(450)}},
             {Option::oat_milk, Option::extra_shot, Option::vanilla_syrup, Option::caramel_syrup}},
            {"tea", "Tea", {{Size::small, cents(250)}, {Size::large, cents(300)}},
             {Option::oat_milk}},
        },
        {{Option::oat_milk, cents(50)},
         {Option::extra_shot, cents(70)},
         {Option::vanilla_syrup, cents(40)},
         {Option::caramel_syrup, cents(40)}});
}

// "2 x large latte + oat milk + vanilla syrup": the item id, not the name.
std::string describe(const LineRequest& request) {
    std::string text = std::to_string(request.quantity) + " x " +
                       std::string(to_string(request.size)) + " " + request.item_id;
    for (const Option option : request.options) text += " + " + std::string(to_string(option));
    return text;
}

void add(Order& order, const Menu& menu, const LineRequest& request) {
    std::cout << "Add " << describe(request) << ": ";
    if (const auto rejection = order.add(menu, request)) {
        std::cout << "refused, " << to_string(rejection->problem) << " (" << rejection->detail
                  << ")\n";
        return;
    }
    const OrderLine& line = order.lines().back();
    std::cout << to_string(line.unit_price) << " each, " << to_string(line.line_total) << "\n";
}

void advance(OrderQueue& queue, OrderNumber number, Status to) {
    std::cout << "Order " << number << " -> " << to_string(to) << ": ";
    if (const auto rejection = queue.advance(number, to)) {
        std::cout << "refused, " << rejection->detail << "\n";
        return;
    }
    std::cout << "ok\n";
}

}  // namespace

int main() {
    const Menu menu = shop_menu();
    Order order;
    add(order, menu, {"latte", Size::large, {Option::oat_milk, Option::vanilla_syrup}, 2});
    add(order, menu, {"espresso", Size::small, {Option::extra_shot}, 1});
    add(order, menu, {"mocha", Size::medium, {}, 1});
    add(order, menu, {"espresso", Size::large, {}, 1});
    add(order, menu, {"tea", Size::large, {Option::caramel_syrup}, 1});
    add(order, menu, {"tea", Size::small, {}, 11});
    add(order, menu, {"tea", Size::small, {}, 3});
    std::cout << "Total: " << to_string(order.total()) << " for " << order.drink_count()
              << " drinks\n";

    OrderQueue queue;
    const PlaceResult empty = queue.place(Order{});
    std::cout << "Place an empty order: refused, "
              << to_string(std::get<Rejection>(empty).problem) << "\n";
    const OrderNumber number = std::get<OrderNumber>(queue.place(std::move(order)));
    std::cout << "Placed as order " << number << "\n";

    advance(queue, number, Status::ready);
    advance(queue, number, Status::preparing);
    advance(queue, number, Status::ready);
    std::cout << "Ready screen shows:";
    for (const OrderNumber ready : queue.numbers_in(Status::ready)) std::cout << " " << ready;
    std::cout << "\n";
    advance(queue, number, Status::collected);
    advance(queue, number, Status::collected);
    advance(queue, 7, Status::preparing);
}
