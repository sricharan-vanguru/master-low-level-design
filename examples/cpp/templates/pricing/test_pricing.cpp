// CPP-13 tests: both forms compute the same totals, the concept accepts and
// rejects the right types, and configuration parsing is strict.
#include "pricing.hpp"

#include <lld_test.hpp>

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using lld::templates::Checkout;
using lld::templates::HalfPrice;
using lld::templates::NoDiscount;
using lld::templates::PercentOff;
using lld::templates::PricingRule;
using lld::templates::PricingRuleLike;
using lld::templates::rule_from_config;
using lld::templates::RuntimeCheckout;
using lld::templates::total_price;

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK_EQ(actual, expected) records a
// failure, printing both values, unless they are equal, and
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws that
// type of exception. They come from the site's small test header,
// lld_test.hpp.

// A rule type written only for the tests: neither form needs changing.
// Every item costs `cents`, whatever its base price; the unnamed int
// parameter says "this argument is deliberately not used".
struct FixedPrice {
    int cents;
    [[nodiscard]] int price(int) const { return cents; }
};

// static_assert(condition) is checked by the compiler: if the condition is
// false, the file does not compile. So these lines test the concept before
// any test runs. PricingRuleLike<X> is true or false for each type X.
static_assert(PricingRuleLike<HalfPrice>);
static_assert(PricingRuleLike<PercentOff>);  // the runtime classes qualify too
static_assert(PricingRuleLike<FixedPrice>);
static_assert(!PricingRuleLike<int>);          // an int has no price() at all
static_assert(!PricingRuleLike<std::string>);  // nor does a string

// The same prices through the virtual form and the template form must give
// the same total. 25% off: 999 * 75 / 100 = 749, 1 * 75 / 100 = 0 (the
// fraction is dropped), 250 * 75 / 100 = 187.
LLD_TEST(both_forms_agree) {
    const std::vector<int> prices{999, 1, 250};
    RuntimeCheckout till(std::make_unique<PercentOff>(25));
    for (const int price : prices) till.scan(price);
    LLD_CHECK_EQ(till.total(), total_price(prices, PercentOff(25)));
    LLD_CHECK_EQ(till.total(), 749 + 0 + 187);  // each item rounds down
}

// Checkout<FixedPrice> charges 100 for each item, so two items cost 200
// whatever was scanned. A checkout with no items totals 0.
LLD_TEST(class_template_uses_its_rule) {
    Checkout<FixedPrice> checkout(FixedPrice{100});
    checkout.scan(5);
    checkout.scan(5000);
    LLD_CHECK_EQ(checkout.total(), 200);
    LLD_CHECK_EQ(Checkout<HalfPrice>(HalfPrice{}).total(), 0);
}

// set_rule swaps the rule while the program runs; the items stay. A null
// rule is refused with an exception and leaves the old rule in place.
LLD_TEST(runtime_rule_can_be_replaced) {
    RuntimeCheckout till(std::make_unique<NoDiscount>());
    till.scan(1000);
    LLD_CHECK_EQ(till.total(), 1000);
    till.set_rule(std::make_unique<PercentOff>(50));
    LLD_CHECK_EQ(till.total(), 500);
    LLD_CHECK_THROWS(till.set_rule(nullptr), std::invalid_argument);
    LLD_CHECK_EQ(till.total(), 500);  // a rejected rule changes nothing
}

// Good texts give the right rule (20% off 1000 is 800). Each bad text throws:
// no number after the colon, a number followed by junk, a number outside
// 0..100 (refused by PercentOff's constructor), and an unknown rule name.
// rule_from_config(...)->price(1000) calls price on the returned rule; the
// temporary unique_ptr deletes it at the end of the statement.
LLD_TEST(configuration_is_parsed_strictly) {
    LLD_CHECK_EQ(rule_from_config("percent-off:20")->price(1000), 800);
    LLD_CHECK_EQ(rule_from_config("none")->price(1000), 1000);
    LLD_CHECK_THROWS(rule_from_config("percent-off:"), std::invalid_argument);
    LLD_CHECK_THROWS(rule_from_config("percent-off:20x"), std::invalid_argument);
    LLD_CHECK_THROWS(rule_from_config("percent-off:120"), std::invalid_argument);
    LLD_CHECK_THROWS(rule_from_config("half"), std::invalid_argument);
}
// [/snippet:tests]
