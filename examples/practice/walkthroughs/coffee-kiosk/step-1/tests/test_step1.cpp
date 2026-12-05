// Step 1: the menu, building an order line by line with its checks, prices
// in cents, and the order queue. Tests are named after the acceptance
// criteria on the PRC-09 page.

#include <map>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "lld_test.hpp"
#include "menu.hpp"
#include "order.hpp"
#include "order_queue.hpp"

using namespace kiosk;

namespace kiosk {
std::ostream& operator<<(std::ostream& out, Money money) { return out << to_string(money); }
std::ostream& operator<<(std::ostream& out, Status status) { return out << to_string(status); }
std::ostream& operator<<(std::ostream& out, Problem problem) { return out << to_string(problem); }
std::ostream& operator<<(std::ostream& out, const std::optional<Problem>& problem) {
    return out << (problem ? to_string(*problem) : "accepted");
}
std::ostream& operator<<(std::ostream& out, const std::vector<OrderNumber>& numbers) {
    for (const OrderNumber number : numbers) out << number << ' ';
    return out;
}
}  // namespace kiosk

namespace {

// Latte in three sizes with every option; espresso in one size with one
// option; tea in two sizes with oat milk only.
Menu test_menu() {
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

// The reason a line was refused, or nullopt if it was added. Also checks
// that a refusal left the order exactly as it was.
std::optional<Problem> refusal_of(Order& order, const Menu& menu, const LineRequest& request) {
    const std::size_t lines_before = order.lines().size();
    const Money total_before = order.total();
    const std::optional<Rejection> rejection = order.add(menu, request);
    if (!rejection) return std::nullopt;
    LLD_CHECK_EQ(order.lines().size(), lines_before);
    LLD_CHECK_EQ(order.total(), total_before);
    LLD_CHECK(!rejection->detail.empty());
    return rejection->problem;
}

std::optional<Problem> problem_of(const std::optional<Rejection>& rejection) {
    return rejection ? std::optional{rejection->problem} : std::nullopt;
}

// An order with one small tea, for tests that only need a non-empty order.
Order one_tea(const Menu& menu) {
    Order order;
    LLD_CHECK(!order.add(menu, {"tea", Size::small, {}, 1}));
    return order;
}

OrderNumber place(OrderQueue& queue, Order order) {
    const PlaceResult result = queue.place(std::move(order));
    LLD_CHECK(std::holds_alternative<OrderNumber>(result));
    const auto* number = std::get_if<OrderNumber>(&result);
    return number ? *number : 0;
}

}  // namespace

// [snippet:menu-tests]
LLD_TEST(ac_1_1_the_menu_finds_items_by_id_and_prices_options) {
    const Menu menu = test_menu();
    const MenuItem* latte = menu.find("latte");
    LLD_CHECK(latte != nullptr);
    if (latte != nullptr) LLD_CHECK_EQ(latte->prices.at(Size::large), cents(450));
    LLD_CHECK(menu.find("mocha") == nullptr);
    LLD_CHECK(menu.find("") == nullptr);
    LLD_CHECK_EQ(menu.price_of(Option::extra_shot), cents(70));
}

LLD_TEST(ac_1_2_a_menu_set_up_wrong_is_refused) {
    const MenuItem tea{"tea", "Tea", {{Size::small, cents(250)}}, {}};
    const std::map<Option, Money> no_options;
    LLD_CHECK_THROWS(Menu({}, no_options), std::invalid_argument);
    LLD_CHECK_THROWS(Menu({{"", "Tea", {{Size::small, cents(250)}}, {}}}, no_options),
                     std::invalid_argument);
    LLD_CHECK_THROWS(Menu({{"tea", "", {{Size::small, cents(250)}}, {}}}, no_options),
                     std::invalid_argument);
    LLD_CHECK_THROWS(Menu({tea, tea}, no_options), std::invalid_argument);
    LLD_CHECK_THROWS(Menu({{"tea", "Tea", {}, {}}}, no_options), std::invalid_argument);
    LLD_CHECK_THROWS(Menu({{"tea", "Tea", {{Size::small, cents(0)}}, {}}}, no_options),
                     std::invalid_argument);
    LLD_CHECK_THROWS(Menu({{"tea", "Tea", {{Size::small, max_price + cents(1)}}, {}}}, no_options),
                     std::invalid_argument);
    // Oat milk is allowed on the tea but has no price.
    LLD_CHECK_THROWS(Menu({{"tea", "Tea", {{Size::small, cents(250)}}, {Option::oat_milk}}},
                          no_options),
                     std::invalid_argument);
    LLD_CHECK_THROWS(Menu({tea}, {{Option::oat_milk, cents(-1)}}), std::invalid_argument);
    LLD_CHECK_THROWS(Menu({tea}, {{Option::oat_milk, max_price + cents(1)}}),
                     std::invalid_argument);
    // The edges that are allowed: a free option, and prices of exactly
    // 0.01 and max_price.
    const Menu edges({{"tea", "Tea", {{Size::small, cents(1)}, {Size::large, max_price}},
                       {Option::oat_milk}}},
                     {{Option::oat_milk, cents(0)}, {Option::extra_shot, max_price}});
    LLD_CHECK_EQ(edges.price_of(Option::oat_milk), cents(0));
}
// [/snippet:menu-tests]

// [snippet:line-tests]
LLD_TEST(ac_2_1_a_line_costs_the_size_price_plus_options_times_quantity) {
    const Menu menu = test_menu();
    Order order;
    // (4.50 + 0.50 oat milk + 0.40 vanilla) * 2 = 10.80
    LLD_CHECK(
        !order.add(menu, {"latte", Size::large, {Option::oat_milk, Option::vanilla_syrup}, 2}));
    LLD_CHECK_EQ(order.lines().size(), std::size_t{1});
    const OrderLine& line = order.lines().front();
    LLD_CHECK_EQ(line.name, std::string("Latte"));
    LLD_CHECK_EQ(line.unit_price, cents(540));
    LLD_CHECK_EQ(line.line_total, cents(1080));
    // No options: the size price alone.
    LLD_CHECK(!order.add(menu, {"latte", Size::small, {}, 1}));
    LLD_CHECK_EQ(order.lines().back().line_total, cents(350));
}

LLD_TEST(ac_2_2_an_unknown_item_is_refused) {
    const Menu menu = test_menu();
    Order order;
    LLD_CHECK_EQ(refusal_of(order, menu, {"mocha", Size::medium, {}, 1}),
                 std::optional{Problem::unknown_item});
    LLD_CHECK_EQ(refusal_of(order, menu, {"Latte", Size::medium, {}, 1}),
                 std::optional{Problem::unknown_item});  // ids are exact, case included
}

LLD_TEST(ac_2_3_a_size_the_drink_is_not_sold_in_is_refused) {
    const Menu menu = test_menu();
    Order order;
    LLD_CHECK_EQ(refusal_of(order, menu, {"espresso", Size::large, {}, 1}),
                 std::optional{Problem::size_not_offered});
    LLD_CHECK_EQ(refusal_of(order, menu, {"tea", Size::medium, {}, 1}),
                 std::optional{Problem::size_not_offered});
}

LLD_TEST(ac_2_4_an_option_the_drink_does_not_allow_is_refused) {
    const Menu menu = test_menu();
    Order order;
    LLD_CHECK_EQ(refusal_of(order, menu, {"tea", Size::small, {Option::caramel_syrup}, 1}),
                 std::optional{Problem::option_not_allowed});
    // One allowed option does not excuse a second one that is not allowed.
    LLD_CHECK_EQ(refusal_of(order, menu, {"tea", Size::small,
                                          {Option::oat_milk, Option::extra_shot}, 1}),
                 std::optional{Problem::option_not_allowed});
    LLD_CHECK_EQ(refusal_of(order, menu, {"tea", Size::small, {Option::oat_milk}, 1}),
                 std::optional<Problem>{});
}

LLD_TEST(ac_2_5_a_line_has_1_to_10_drinks) {
    const Menu menu = test_menu();
    Order order;
    for (const int bad : {0, -1, max_quantity_per_line + 1}) {
        LLD_CHECK_EQ(refusal_of(order, menu, {"tea", Size::small, {}, bad}),
                     std::optional{Problem::quantity_out_of_range});
    }
    LLD_CHECK_EQ(refusal_of(order, menu, {"tea", Size::small, {}, 1}), std::optional<Problem>{});
    LLD_CHECK_EQ(refusal_of(order, menu, {"tea", Size::small, {}, max_quantity_per_line}),
                 std::optional<Problem>{});
    LLD_CHECK_EQ(order.drink_count(), 11);
}

LLD_TEST(ac_2_6_an_order_holds_at_most_20_drinks) {
    const Menu menu = test_menu();
    Order order;
    LLD_CHECK(!order.add(menu, {"tea", Size::small, {}, 10}));
    LLD_CHECK(!order.add(menu, {"tea", Size::large, {}, 9}));
    LLD_CHECK_EQ(refusal_of(order, menu, {"latte", Size::small, {}, 2}),
                 std::optional{Problem::order_too_large});
    LLD_CHECK_EQ(refusal_of(order, menu, {"latte", Size::small, {}, 1}), std::optional<Problem>{});
    LLD_CHECK_EQ(order.drink_count(), max_drinks_per_order);
    LLD_CHECK_EQ(refusal_of(order, menu, {"latte", Size::small, {}, 1}),
                 std::optional{Problem::order_too_large});
}

LLD_TEST(ac_2_7_the_first_mistake_in_a_line_is_the_one_reported) {
    const Menu menu = test_menu();
    Order order;
    // Wrong size and a quantity of zero: the size is reported.
    LLD_CHECK_EQ(refusal_of(order, menu, {"espresso", Size::large, {}, 0}),
                 std::optional{Problem::size_not_offered});
    // A forbidden option and a quantity of eleven: the option is reported.
    LLD_CHECK_EQ(refusal_of(order, menu, {"tea", Size::small, {Option::extra_shot}, 11}),
                 std::optional{Problem::option_not_allowed});
}
// [/snippet:line-tests]

LLD_TEST(ac_3_1_the_total_adds_up_the_lines) {
    const Menu menu = test_menu();
    Order order;
    LLD_CHECK_EQ(order.total(), cents(0));
    LLD_CHECK(order.empty());
    LLD_CHECK(
        !order.add(menu, {"latte", Size::large, {Option::oat_milk, Option::vanilla_syrup}, 2}));
    LLD_CHECK(!order.add(menu, {"espresso", Size::small, {Option::extra_shot}, 1}));
    LLD_CHECK(!order.add(menu, {"tea", Size::small, {}, 3}));
    // 10.80 + 3.20 + 7.50
    LLD_CHECK_EQ(order.total(), cents(2150));
    LLD_CHECK_EQ(order.drink_count(), 6);
}

LLD_TEST(ac_3_2_an_order_keeps_the_price_it_was_given) {
    Order order;
    {
        // The order copies the name and prices, so it does not need the
        // menu once the line is added: this menu is destroyed at the }.
        const Menu menu = test_menu();
        LLD_CHECK(!order.add(menu, {"tea", Size::large, {}, 2}));
    }
    LLD_CHECK_EQ(order.lines().front().name, std::string("Tea"));
    LLD_CHECK_EQ(order.total(), cents(600));
}

// [snippet:queue-tests]
LLD_TEST(ac_4_1_placed_orders_get_numbers_from_1_and_start_as_placed) {
    const Menu menu = test_menu();
    OrderQueue queue;
    LLD_CHECK_EQ(place(queue, one_tea(menu)), 1);
    LLD_CHECK_EQ(place(queue, one_tea(menu)), 2);
    const PlacedOrder* first = queue.find(1);
    LLD_CHECK(first != nullptr);
    if (first != nullptr) {
        LLD_CHECK_EQ(first->number, 1);
        LLD_CHECK_EQ(first->status, Status::placed);
        LLD_CHECK_EQ(first->order.total(), cents(250));
    }
}

LLD_TEST(ac_4_2_an_empty_order_is_refused_without_using_a_number) {
    const Menu menu = test_menu();
    OrderQueue queue;
    const PlaceResult result = queue.place(Order{});
    const auto* rejection = std::get_if<Rejection>(&result);
    LLD_CHECK(rejection != nullptr);
    if (rejection != nullptr) LLD_CHECK_EQ(rejection->problem, Problem::empty_order);
    LLD_CHECK(queue.find(1) == nullptr);
    LLD_CHECK_EQ(place(queue, one_tea(menu)), 1);
}

LLD_TEST(ac_4_3_an_order_moves_forward_one_step_at_a_time) {
    const Menu menu = test_menu();
    OrderQueue queue;
    const OrderNumber number = place(queue, one_tea(menu));
    for (const Status to : {Status::preparing, Status::ready, Status::collected}) {
        LLD_CHECK_EQ(problem_of(queue.advance(number, to)), std::optional<Problem>{});
        LLD_CHECK_EQ(queue.find(number)->status, to);
    }
}

LLD_TEST(ac_4_4_every_other_move_is_refused_and_changes_nothing) {
    const Menu menu = test_menu();
    OrderQueue queue;
    const OrderNumber number = place(queue, one_tea(menu));
    const auto refused = [&queue, number](Status to) {
        const Status before = queue.find(number)->status;
        const std::optional<Problem> problem = problem_of(queue.advance(number, to));
        LLD_CHECK_EQ(queue.find(number)->status, before);
        return problem;
    };
    const std::optional<Problem> not_allowed{Problem::step_not_allowed};
    // From placed: staying put, skipping one step, skipping two.
    LLD_CHECK_EQ(refused(Status::placed), not_allowed);
    LLD_CHECK_EQ(refused(Status::ready), not_allowed);
    LLD_CHECK_EQ(refused(Status::collected), not_allowed);
    LLD_CHECK(!queue.advance(number, Status::preparing));
    // From preparing: back, staying put, skipping.
    LLD_CHECK_EQ(refused(Status::placed), not_allowed);
    LLD_CHECK_EQ(refused(Status::preparing), not_allowed);
    LLD_CHECK_EQ(refused(Status::collected), not_allowed);
    LLD_CHECK(!queue.advance(number, Status::ready));
    // From ready: back two steps, back one, staying put.
    LLD_CHECK_EQ(refused(Status::placed), not_allowed);
    LLD_CHECK_EQ(refused(Status::preparing), not_allowed);
    LLD_CHECK_EQ(refused(Status::ready), not_allowed);
    LLD_CHECK(!queue.advance(number, Status::collected));
    // A collected order goes nowhere.
    for (const Status to : {Status::placed, Status::preparing, Status::ready, Status::collected}) {
        LLD_CHECK_EQ(refused(to), not_allowed);
    }
}

LLD_TEST(ac_4_5_an_unknown_order_number_is_refused) {
    const Menu menu = test_menu();
    OrderQueue queue;
    LLD_CHECK_EQ(problem_of(queue.advance(1, Status::preparing)),
                 std::optional{Problem::unknown_order});
    place(queue, one_tea(menu));
    for (const OrderNumber bad : {0, -1, 2}) {
        LLD_CHECK_EQ(problem_of(queue.advance(bad, Status::preparing)),
                     std::optional{Problem::unknown_order});
        LLD_CHECK(queue.find(bad) == nullptr);
    }
}

LLD_TEST(ac_4_6_screens_list_orders_by_status_oldest_first) {
    const Menu menu = test_menu();
    OrderQueue queue;
    for (int i = 0; i < 4; ++i) place(queue, one_tea(menu));
    LLD_CHECK(!queue.advance(3, Status::preparing));
    LLD_CHECK(!queue.advance(1, Status::preparing));
    LLD_CHECK(!queue.advance(3, Status::ready));
    LLD_CHECK_EQ(queue.numbers_in(Status::placed), (std::vector<OrderNumber>{2, 4}));
    LLD_CHECK_EQ(queue.numbers_in(Status::preparing), (std::vector<OrderNumber>{1}));
    LLD_CHECK_EQ(queue.numbers_in(Status::ready), (std::vector<OrderNumber>{3}));
    LLD_CHECK(queue.numbers_in(Status::collected).empty());
}

LLD_TEST(ac_4_7_the_queue_keeps_its_own_copy_of_a_placed_order) {
    const Menu menu = test_menu();
    OrderQueue queue;
    Order order = one_tea(menu);
    const OrderNumber number = place(queue, order);  // passes a copy; `order` is still ours
    LLD_CHECK(!order.add(menu, {"latte", Size::large, {}, 1}));
    LLD_CHECK_EQ(queue.find(number)->order.lines().size(), std::size_t{1});
    LLD_CHECK_EQ(queue.find(number)->order.total(), cents(250));
}
// [/snippet:queue-tests]
