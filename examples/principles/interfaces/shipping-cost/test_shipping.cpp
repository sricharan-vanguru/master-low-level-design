#include <memory>
#include <stdexcept>

#include "before.hpp"
#include "lld_test.hpp"
#include "order.hpp"
#include "rates.hpp"
#include "shipping_options.hpp"

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from the
// site's small test header, lld_test.hpp.

// Each rate is tested with a Parcel made up in the test: no Order needed.
// {2000, 0, false} builds a Parcel: 2000 g, goods worth 0, at home.
// Comparing the std::optional<int> result with 450 is true only if the
// optional holds a value and that value is 450.
// 2000 g is exactly the limit (no extra kg); 2001 g starts one extra kg
// (+1.50); 3001 g starts two (+3.00); abroad doubles 6.00 to 12.00.
LLD_TEST(post_charges_per_started_kilogram_above_two) {
    const PostRate post;
    LLD_CHECK(post.cost_cents({2000, 0, false}) == 450);
    LLD_CHECK(post.cost_cents({2001, 0, false}) == 600);
    LLD_CHECK(post.cost_cents({3001, 0, false}) == 750);
    LLD_CHECK(post.cost_cents({2001, 0, true}) == 1200);  // abroad: double
}

// 10 kg is still the flat 9.90; 1 g more starts a kilogram (+0.80).
LLD_TEST(courier_is_flat_up_to_ten_kilograms) {
    const CourierRate courier;
    LLD_CHECK(courier.cost_cents({10000, 0, false}) == 990);
    LLD_CHECK(courier.cost_cents({10001, 0, false}) == 1070);
    LLD_CHECK(courier.cost_cents({500, 0, true}) == 2190);  // abroad: +12.00
}

// At home the answer is a real 0; abroad it is an empty optional, which
// has_value() reports as false.
LLD_TEST(collect_in_store_is_free_at_home_and_unavailable_abroad) {
    const CollectInStore collect;
    LLD_CHECK(collect.cost_cents({5000, 0, false}) == 0);
    LLD_CHECK(!collect.cost_cents({5000, 0, true}).has_value());
}

// Composition: one offer class works with every carrier.
// The second field of each Parcel is the goods value: 49.99 pays the
// courier's 9.90, 50.00 ships free. Wrapping collect in store, even a
// threshold of 0 cannot make it ship abroad. A null inner rate is refused
// (nullptr converts to an empty std::unique_ptr).
LLD_TEST(free_above_wraps_any_rate) {
    const FreeAbove free_courier{5000, std::make_unique<CourierRate>()};
    LLD_CHECK(free_courier.cost_cents({800, 4999, false}) == 990);
    LLD_CHECK(free_courier.cost_cents({800, 5000, false}) == 0);
    const FreeAbove free_collect{0, std::make_unique<CollectInStore>()};
    LLD_CHECK(!free_collect.cost_cents({800, 9000, true}).has_value());
    LLD_CHECK_THROWS(FreeAbove(5000, nullptr), std::invalid_argument);
}

// Choosing another way to ship does not copy or rebuild the order.
// PostRate{} is a temporary rate that lives until the end of the line,
// long enough for quote to use it. `by_post && ...` checks that the quote
// exists before reading it with ->. Two books: 3600 cents, 800 g.
// The last check: an item with quantity 0 is refused.
LLD_TEST(one_order_is_quoted_with_any_rate) {
    Order order{false};
    order.add({"book", 1800, 400, 2});
    const auto by_post = quote(order, PostRate{});
    const auto by_courier = quote(order, CourierRate{});
    LLD_CHECK(by_post && by_post->total_cents() == 3600 + 450);
    LLD_CHECK(by_courier && by_courier->total_cents() == 3600 + 990);
    LLD_CHECK_THROWS(order.add({"pen", 100, 10, 0}), std::invalid_argument);
}

// find returns a reference to the stored rate, which is used at once. A
// second "post", a null rate, and an unknown name are all refused. (void)
// says find's result is ignored on purpose; find is [[nodiscard]].
LLD_TEST(options_own_rates_and_refuse_bad_names) {
    ShippingOptions options;
    options.add("post", std::make_unique<PostRate>());
    LLD_CHECK(options.find("post").cost_cents({100, 0, false}) == 450);
    LLD_CHECK_THROWS(options.add("post", std::make_unique<CourierRate>()), std::invalid_argument);
    LLD_CHECK_THROWS(options.add("none", nullptr), std::invalid_argument);
    LLD_CHECK_THROWS((void)options.find("drone"), std::out_of_range);
}

// The composed rates charge what the five subclasses charged.
// A 2600 g lamp (29.00) goes into each of the five old objects and into
// two new orders. Each old class is then compared with the matching
// order-and-rate pair. quote(...)-> reads the Quote without checking it is
// there; that is safe here because post and courier can always ship.
// Then a 55.00 atlas pushes the goods to 84.00, above the 50.00 threshold,
// and both designs must agree that post is now free.
LLD_TEST(composed_rates_match_the_old_subclasses) {
    const Item heavy{"lamp", 2900, 2600, 1};
    before::Order post;
    before::ExpressOrder express;
    before::InternationalOrder post_abroad;
    before::InternationalExpressOrder express_abroad;
    before::FreeShippingOrder free_post;
    post.add(heavy);
    express.add(heavy);
    post_abroad.add(heavy);
    express_abroad.add(heavy);
    free_post.add(heavy);

    Order home{false};
    home.add(heavy);
    Order abroad{true};
    abroad.add(heavy);
    const FreeAbove free_from_50{5000, std::make_unique<PostRate>()};

    LLD_CHECK(quote(home, PostRate{})->shipping_cents == post.shipping_cents());
    LLD_CHECK(quote(home, CourierRate{})->shipping_cents == express.shipping_cents());
    LLD_CHECK(quote(abroad, PostRate{})->shipping_cents == post_abroad.shipping_cents());
    LLD_CHECK(quote(abroad, CourierRate{})->shipping_cents == express_abroad.shipping_cents());
    LLD_CHECK(quote(home, free_from_50)->shipping_cents == free_post.shipping_cents());

    // Above the threshold, both designs ship for free.
    const Item atlas{"atlas", 5500, 1200, 1};
    free_post.add(atlas);
    home.add(atlas);
    LLD_CHECK(free_post.shipping_cents() == 0);
    LLD_CHECK(quote(home, free_from_50)->shipping_cents == free_post.shipping_cents());
}
// [/snippet:tests]
