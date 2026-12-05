// PRC-09 step 2 demo: happy hour, 20% off large drinks from 16:00 to 18:00.
// The same order is priced at 15:59 and 16:00, placed at 17:59 and at
// 18:00, and the order placed at 17:59 keeps its happy-hour price.

#include <iostream>
#include <string>
#include <variant>
#include <vector>

#include "clock.hpp"
#include "menu.hpp"
#include "order.hpp"
#include "order_queue.hpp"
#include "promotion.hpp"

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

// Prints each line with its discount, then the totals.
void show(const Quote& quote) {
    for (const QuotedLine& quoted : quote.lines) {
        std::cout << "  " << describe(quoted.line.request) << ": "
                  << to_string(quoted.line.line_total);
        if (quoted.promotion) {
            std::cout << " - " << to_string(quoted.discount) << " " << *quoted.promotion << " = "
                      << to_string(quoted.total);
        }
        std::cout << "\n";
    }
    std::cout << "  Subtotal " << to_string(quote.subtotal) << ", discount "
              << to_string(quote.discount) << ", total " << to_string(quote.total) << "\n";
}

void preview_at(ManualClock& clock, const OrderQueue& queue, const Order& order, TimeOfDay time) {
    clock.set(time);
    std::cout << "Preview at " << to_string(time) << ":\n";
    show(queue.preview(order));
}

// Places a copy of the order (the parameter is a const reference, and
// place takes its argument by value), so the same order can be placed twice.
OrderNumber place_at(ManualClock& clock, OrderQueue& queue, const Order& order, TimeOfDay time) {
    clock.set(time);
    const OrderNumber number = std::get<OrderNumber>(queue.place(order));
    std::cout << "Placed at " << to_string(time) << " as order " << number << ", pays "
              << to_string(queue.find(number)->quote.total) << "\n";
    return number;
}

}  // namespace

int main() {
    const Menu menu = shop_menu();
    Order order;
    for (const LineRequest& request : std::vector<LineRequest>{
             {"latte", Size::large, {Option::oat_milk, Option::vanilla_syrup}, 2},
             {"espresso", Size::small, {Option::extra_shot}, 1},
             {"tea", Size::large, {}, 1},
         }) {
        if (order.add(menu, request)) std::cout << "unexpected refusal\n";
    }

    // The clock is declared before the queue, so it is destroyed after it:
    // the queue keeps a reference to the clock.
    ManualClock clock(at(15, 59));
    OrderQueue queue(clock, Promotions({{"happy hour", Size::large, 20, at(16, 0), at(18, 0)}}));

    preview_at(clock, queue, order, at(15, 59));
    preview_at(clock, queue, order, at(16, 0));
    const OrderNumber early = place_at(clock, queue, order, at(17, 59));
    const OrderNumber late = place_at(clock, queue, order, at(18, 0));

    clock.set(at(18, 30));
    const PlacedOrder& first = *queue.find(early);
    std::cout << "At " << to_string(clock.now()) << ": order " << early << " (placed "
              << to_string(first.placed_at) << ") still pays " << to_string(first.quote.total)
              << ", order " << late << " pays " << to_string(queue.find(late)->quote.total)
              << "\n";
}
