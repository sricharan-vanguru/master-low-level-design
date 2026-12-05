// Step 2: every step-1 test, adapted where step 2 changed the interface
// (total() became subtotal(); the queue needs a clock and promotions), then
// the tests for the changed requirement, time-boxed promotions. Tests are
// named after the acceptance criteria on the PRC-09 page.

#include <map>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "clock.hpp"
#include "lld_test.hpp"
#include "menu.hpp"
#include "order.hpp"
#include "order_queue.hpp"
#include "promotion.hpp"

using namespace kiosk;

namespace kiosk {
std::ostream& operator<<(std::ostream& out, Money money) { return out << to_string(money); }
std::ostream& operator<<(std::ostream& out, Status status) { return out << to_string(status); }
std::ostream& operator<<(std::ostream& out, Problem problem) { return out << to_string(problem); }
std::ostream& operator<<(std::ostream& out, TimeOfDay time) { return out << to_string(time); }
std::ostream& operator<<(std::ostream& out, const std::optional<std::string>& name) {
    return out << (name ? *name : "no promotion");
}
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
    const Money total_before = order.subtotal();
    const std::optional<Rejection> rejection = order.add(menu, request);
    if (!rejection) return std::nullopt;
    LLD_CHECK_EQ(order.lines().size(), lines_before);
    LLD_CHECK_EQ(order.subtotal(), total_before);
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
    LLD_CHECK_EQ(order.subtotal(), cents(0));
    LLD_CHECK(order.empty());
    LLD_CHECK(
        !order.add(menu, {"latte", Size::large, {Option::oat_milk, Option::vanilla_syrup}, 2}));
    LLD_CHECK(!order.add(menu, {"espresso", Size::small, {Option::extra_shot}, 1}));
    LLD_CHECK(!order.add(menu, {"tea", Size::small, {}, 3}));
    // 10.80 + 3.20 + 7.50
    LLD_CHECK_EQ(order.subtotal(), cents(2150));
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
    LLD_CHECK_EQ(order.subtotal(), cents(600));
}

// [snippet:queue-tests]
LLD_TEST(ac_4_1_placed_orders_get_numbers_from_1_and_start_as_placed) {
    const Menu menu = test_menu();
    const ManualClock clock(at(12, 0));
    OrderQueue queue(clock, Promotions{});
    LLD_CHECK_EQ(place(queue, one_tea(menu)), 1);
    LLD_CHECK_EQ(place(queue, one_tea(menu)), 2);
    const PlacedOrder* first = queue.find(1);
    LLD_CHECK(first != nullptr);
    if (first != nullptr) {
        LLD_CHECK_EQ(first->number, 1);
        LLD_CHECK_EQ(first->status, Status::placed);
        LLD_CHECK_EQ(first->order.subtotal(), cents(250));
    }
}

LLD_TEST(ac_4_2_an_empty_order_is_refused_without_using_a_number) {
    const Menu menu = test_menu();
    const ManualClock clock(at(12, 0));
    OrderQueue queue(clock, Promotions{});
    const PlaceResult result = queue.place(Order{});
    const auto* rejection = std::get_if<Rejection>(&result);
    LLD_CHECK(rejection != nullptr);
    if (rejection != nullptr) LLD_CHECK_EQ(rejection->problem, Problem::empty_order);
    LLD_CHECK(queue.find(1) == nullptr);
    LLD_CHECK_EQ(place(queue, one_tea(menu)), 1);
}

LLD_TEST(ac_4_3_an_order_moves_forward_one_step_at_a_time) {
    const Menu menu = test_menu();
    const ManualClock clock(at(12, 0));
    OrderQueue queue(clock, Promotions{});
    const OrderNumber number = place(queue, one_tea(menu));
    for (const Status to : {Status::preparing, Status::ready, Status::collected}) {
        LLD_CHECK_EQ(problem_of(queue.advance(number, to)), std::optional<Problem>{});
        LLD_CHECK_EQ(queue.find(number)->status, to);
    }
}

LLD_TEST(ac_4_4_every_other_move_is_refused_and_changes_nothing) {
    const Menu menu = test_menu();
    const ManualClock clock(at(12, 0));
    OrderQueue queue(clock, Promotions{});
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
    const ManualClock clock(at(12, 0));
    OrderQueue queue(clock, Promotions{});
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
    const ManualClock clock(at(12, 0));
    OrderQueue queue(clock, Promotions{});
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
    const ManualClock clock(at(12, 0));
    OrderQueue queue(clock, Promotions{});
    Order order = one_tea(menu);
    const OrderNumber number = place(queue, order);  // passes a copy; `order` is still ours
    LLD_CHECK(!order.add(menu, {"latte", Size::large, {}, 1}));
    LLD_CHECK_EQ(queue.find(number)->order.lines().size(), std::size_t{1});
    LLD_CHECK_EQ(queue.find(number)->order.subtotal(), cents(250));
}
// [/snippet:queue-tests]

namespace {

const Promotion happy_hour{"happy hour", Size::large, 20, at(16, 0), at(18, 0)};

// An order with one line, for promotion tests.
Order order_of(const Menu& menu, const LineRequest& request) {
    Order order;
    LLD_CHECK(!order.add(menu, request));
    return order;
}

// The quote for a one-line order at a time.
QuotedLine only_line(const Menu& menu, const LineRequest& request, const Promotions& promotions,
                     TimeOfDay time) {
    const Quote q = quote(order_of(menu, request), promotions, time);
    LLD_CHECK_EQ(q.lines.size(), std::size_t{1});
    return q.lines.empty() ? QuotedLine{} : q.lines.front();
}

}  // namespace

LLD_TEST(ac_5_1_times_of_day_are_checked) {
    LLD_CHECK_EQ(at(0, 0).minutes, 0);
    LLD_CHECK_EQ(at(23, 59).minutes, minutes_per_day - 1);
    LLD_CHECK_EQ(at(16, 30).minutes, 990);
    LLD_CHECK_EQ(to_string(at(9, 5)), std::string("09:05"));
    LLD_CHECK_THROWS(at(24, 0), std::invalid_argument);
    LLD_CHECK_THROWS(at(-1, 0), std::invalid_argument);
    LLD_CHECK_THROWS(at(9, 60), std::invalid_argument);
    LLD_CHECK_THROWS(at(9, -1), std::invalid_argument);
}

LLD_TEST(ac_5_2_a_promotion_set_up_wrong_is_refused) {
    const auto with = [](auto change) {
        Promotion promotion = happy_hour;
        change(promotion);
        return std::vector<Promotion>{promotion};
    };
    LLD_CHECK_THROWS(Promotions(with([](Promotion& p) { p.name.clear(); })),
                     std::invalid_argument);
    LLD_CHECK_THROWS(Promotions(with([](Promotion& p) { p.percent = 0; })), std::invalid_argument);
    LLD_CHECK_THROWS(Promotions(with([](Promotion& p) { p.percent = 101; })),
                     std::invalid_argument);
    LLD_CHECK_THROWS(Promotions(with([](Promotion& p) { p.ends = p.starts; })),
                     std::invalid_argument);
    LLD_CHECK_THROWS(Promotions(with([](Promotion& p) { std::swap(p.starts, p.ends); })),
                     std::invalid_argument);
    LLD_CHECK_THROWS(Promotions(with([](Promotion& p) { p.ends = TimeOfDay{minutes_per_day}; })),
                     std::invalid_argument);
    LLD_CHECK_THROWS(Promotions(with([](Promotion& p) { p.starts = TimeOfDay{-1}; })),
                     std::invalid_argument);
    // The edges that are allowed: 1% and 100%, and a window of one minute.
    const Promotions edges(std::vector<Promotion>{
        with([](Promotion& p) { p.percent = 1; }).front(),
        with([](Promotion& p) { p.percent = 100; p.ends = TimeOfDay{p.starts.minutes + 1}; })
            .front()});
    const auto percent_at = [&edges](TimeOfDay time) {
        const Promotion* best = edges.best_for(Size::large, time);
        return best == nullptr ? 0 : best->percent;  // 0: no promotion applies
    };
    LLD_CHECK_EQ(percent_at(at(16, 0)), 100);
    LLD_CHECK_EQ(percent_at(at(16, 1)), 1);
}

// [snippet:promotion-tests]
LLD_TEST(ac_6_1_happy_hour_takes_20_percent_off_large_lines_options_included) {
    const Menu menu = test_menu();
    const Promotions promotions({happy_hour});
    // 2 x (4.50 + 0.50 + 0.40) = 10.80; 20% is 2.16.
    const QuotedLine line = only_line(
        menu, {"latte", Size::large, {Option::oat_milk, Option::vanilla_syrup}, 2}, promotions,
        at(17, 0));
    LLD_CHECK_EQ(line.line.line_total, cents(1080));
    LLD_CHECK_EQ(line.promotion, std::optional<std::string>{"happy hour"});
    LLD_CHECK_EQ(line.discount, cents(216));
    LLD_CHECK_EQ(line.total, cents(864));
}

LLD_TEST(ac_6_2_the_window_includes_its_start_and_excludes_its_end) {
    const Menu menu = test_menu();
    const Promotions promotions({happy_hour});
    const LineRequest large_tea{"tea", Size::large, {}, 1};
    const auto discount_at = [&](TimeOfDay time) {
        return only_line(menu, large_tea, promotions, time).discount;
    };
    LLD_CHECK_EQ(discount_at(at(15, 59)), cents(0));
    LLD_CHECK_EQ(discount_at(at(16, 0)), cents(60));
    LLD_CHECK_EQ(discount_at(at(17, 59)), cents(60));
    LLD_CHECK_EQ(discount_at(at(18, 0)), cents(0));
    LLD_CHECK_EQ(only_line(menu, large_tea, promotions, at(18, 0)).promotion,
                 std::optional<std::string>{});
}

LLD_TEST(ac_6_3_other_sizes_pay_the_menu_price) {
    const Menu menu = test_menu();
    const Promotions promotions({happy_hour});
    for (const Size size : {Size::small, Size::medium}) {
        const QuotedLine line = only_line(menu, {"latte", size, {}, 3}, promotions, at(17, 0));
        LLD_CHECK_EQ(line.discount, cents(0));
        LLD_CHECK_EQ(line.total, line.line.line_total);
        LLD_CHECK_EQ(line.promotion, std::optional<std::string>{});
    }
}

LLD_TEST(ac_6_4_a_discount_is_rounded_to_the_nearest_cent_half_up) {
    // The rule on its own: below a half rounds down, a half and above up.
    LLD_CHECK_EQ(percent_off(cents(455), 15), cents(68));     // 68.25
    LLD_CHECK_EQ(percent_off(cents(450), 25), cents(113));    // 112.5
    LLD_CHECK_EQ(percent_off(cents(430), 15), cents(65));     // 64.5
    LLD_CHECK_EQ(percent_off(cents(449), 1), cents(4));       // 4.49
    LLD_CHECK_EQ(percent_off(cents(451), 10), cents(45));     // 45.1
    LLD_CHECK_EQ(percent_off(cents(459), 10), cents(46));     // 45.9
    LLD_CHECK_EQ(percent_off(cents(1), 49), cents(0));        // 0.49
    LLD_CHECK_EQ(percent_off(cents(1), 50), cents(1));        // 0.5
    LLD_CHECK_EQ(percent_off(cents(450), 100), cents(450));   // everything
    LLD_CHECK_EQ(percent_off(cents(0), 20), cents(0));
}

LLD_TEST(ac_6_5_the_discount_is_rounded_once_per_line_not_per_drink) {
    const Menu menu = test_menu();
    const Promotions quarter_off({{"quarter off", Size::large, 25, at(16, 0), at(18, 0)}});
    // 3 x 4.50 = 13.50; 25% is 3.375, so 3.38 off. Per drink it would be
    // 1.13 * 3 = 3.39.
    const QuotedLine line = only_line(menu, {"latte", Size::large, {}, 3}, quarter_off, at(17, 0));
    LLD_CHECK_EQ(line.discount, cents(338));
    LLD_CHECK_EQ(line.total, cents(1012));
}

LLD_TEST(ac_6_6_promotions_do_not_add_up_the_biggest_wins) {
    const Menu menu = test_menu();
    const Promotion ten{"ten off", Size::large, 10, at(15, 0), at(17, 0)};
    const Promotion thirty{"thirty off", Size::large, 30, at(16, 30), at(17, 30)};
    const Promotions promotions({ten, happy_hour, thirty});
    const LineRequest large_tea{"tea", Size::large, {}, 1};  // 3.00
    const auto at_time = [&](TimeOfDay time) {
        return only_line(menu, large_tea, promotions, time);
    };
    LLD_CHECK_EQ(at_time(at(15, 30)).discount, cents(30));    // only ten off
    LLD_CHECK_EQ(at_time(at(16, 15)).discount, cents(60));    // ten and happy hour: 20%
    LLD_CHECK_EQ(at_time(at(17, 0)).discount, cents(90));     // happy hour and thirty: 30%
    LLD_CHECK_EQ(at_time(at(17, 0)).promotion, std::optional<std::string>{"thirty off"});
    LLD_CHECK_EQ(at_time(at(17, 45)).discount, cents(60));    // happy hour only
    // A tie goes to the promotion listed first.
    const Promotion also_twenty{"also twenty", Size::large, 20, at(16, 0), at(18, 0)};
    LLD_CHECK_EQ(only_line(menu, large_tea, Promotions({also_twenty, happy_hour}), at(17, 0))
                     .promotion,
                 std::optional<std::string>{"also twenty"});
    LLD_CHECK_EQ(only_line(menu, large_tea, Promotions({happy_hour, also_twenty}), at(17, 0))
                     .promotion,
                 std::optional<std::string>{"happy hour"});
}

LLD_TEST(ac_6_7_the_quote_totals_add_up_line_by_line) {
    const Menu menu = test_menu();
    Order order;
    LLD_CHECK(
        !order.add(menu, {"latte", Size::large, {Option::oat_milk, Option::vanilla_syrup}, 2}));
    LLD_CHECK(!order.add(menu, {"espresso", Size::small, {Option::extra_shot}, 1}));
    LLD_CHECK(!order.add(menu, {"tea", Size::large, {}, 1}));
    const Quote q = quote(order, Promotions({happy_hour}), at(17, 0));
    LLD_CHECK_EQ(q.lines.size(), std::size_t{3});
    // 10.80 + 3.20 + 3.00 = 17.00; discounts 2.16 + 0.00 + 0.60 = 2.76.
    LLD_CHECK_EQ(q.subtotal, order.subtotal());
    LLD_CHECK_EQ(q.subtotal, cents(1700));
    LLD_CHECK_EQ(q.discount, cents(276));
    LLD_CHECK_EQ(q.total, cents(1424));
    Money sum;
    for (const QuotedLine& line : q.lines) sum += line.total;
    LLD_CHECK_EQ(sum, q.total);
    // No promotions at all: the quote is the step-1 total.
    const Quote plain = quote(order, Promotions{}, at(17, 0));
    LLD_CHECK_EQ(plain.discount, cents(0));
    LLD_CHECK_EQ(plain.total, order.subtotal());
}

LLD_TEST(ac_6_8_the_price_is_fixed_when_the_order_is_placed) {
    const Menu menu = test_menu();
    ManualClock clock(at(17, 58));
    OrderQueue queue(clock, Promotions({happy_hour}));
    const Order order = order_of(menu, {"tea", Size::large, {}, 2});  // 6.00
    // The preview follows the clock; it is not a promise.
    LLD_CHECK_EQ(queue.preview(order).total, cents(480));
    clock.set(at(17, 59));
    const OrderNumber early = place(queue, order);
    clock.set(at(18, 0));
    LLD_CHECK_EQ(queue.preview(order).total, cents(600));
    const OrderNumber late = place(queue, order);
    clock.set(at(19, 0));
    const PlacedOrder* first = queue.find(early);
    const PlacedOrder* second = queue.find(late);
    LLD_CHECK(first != nullptr && second != nullptr);
    if (first == nullptr || second == nullptr) return;
    LLD_CHECK_EQ(first->placed_at, at(17, 59));
    LLD_CHECK_EQ(first->quote.total, cents(480));
    LLD_CHECK_EQ(first->quote.discount, cents(120));
    LLD_CHECK_EQ(second->placed_at, at(18, 0));
    LLD_CHECK_EQ(second->quote.total, cents(600));
    // Moving through the statuses does not reprice it either.
    LLD_CHECK(!queue.advance(early, Status::preparing));
    LLD_CHECK_EQ(queue.find(early)->quote.total, cents(480));
}

LLD_TEST(ac_6_9_an_empty_order_is_still_refused) {
    ManualClock clock(at(17, 0));
    OrderQueue queue(clock, Promotions({happy_hour}));
    const PlaceResult result = queue.place(Order{});
    const auto* rejection = std::get_if<Rejection>(&result);
    LLD_CHECK(rejection != nullptr);
    if (rejection != nullptr) LLD_CHECK_EQ(rejection->problem, Problem::empty_order);
    LLD_CHECK(queue.numbers_in(Status::placed).empty());
    // The refusal used no number: the first real order is still order 1.
    LLD_CHECK_EQ(place(queue, one_tea(test_menu())), 1);
}
// [/snippet:promotion-tests]
