#include <memory>
#include <stdexcept>
#include <vector>

#include "before.hpp"
#include "lld_test.hpp"
#include "rate_rules.hpp"
#include "tax_calculator.hpp"

namespace {
std::vector<Line> basket() {
    return {
        {"bread", Category::food, 250, 2},
        {"novel", Category::books, 1200, 1},
        {"t-shirt", Category::clothing, 1500, 2},
        {"coat", Category::clothing, 12000, 1},
        {"lamp", Category::general, 3333, 1},
    };
}

constexpr Rates north{.food_bp = 0, .books_bp = 0, .clothing_bp = 2000, .general_bp = 2000};
constexpr Rates south{.food_bp = 500, .books_bp = 500, .clothing_bp = 1000, .general_bp = 1000};
constexpr Rates east{.food_bp = 0, .books_bp = 0, .clothing_bp = 800, .general_bp = 800};

TaxCalculator two_regions() {
    TaxCalculator calculator;
    calculator.add_region("north", std::make_unique<RateRule>(north));
    calculator.add_region("south", std::make_unique<RateRule>(south));
    return calculator;
}
}  // namespace

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from
// the site's small test header, lld_test.hpp. basket(), north, south,
// east, and two_regions() are helpers defined above this snippet: the
// same five-line basket and rates as main.cpp, and a calculator with
// north and south added.

// The refactoring changed no answer: for both old regions, the new
// calculator and the old switch give the same tax on the same basket.
LLD_TEST(the_new_design_matches_the_old_one) {
    const TaxCalculator calculator = two_regions();
    LLD_CHECK(calculator.tax_cents("north", basket()) ==
              before::tax_cents(basket(), before::Region::north));
    LLD_CHECK(calculator.tax_cents("south", basket()) ==
              before::tax_cents(basket(), before::Region::south));
}

// The OCP test itself: record north's answer, add a region, and check
// that north's answer did not move. 1227 cents is east's total: 960 on
// the coat plus 267 on the lamp (the t-shirts are exempt).
LLD_TEST(adding_a_region_leaves_the_others_alone) {
    TaxCalculator calculator = two_regions();
    const long long north_before = calculator.tax_cents("north", basket());
    calculator.add_region("east",
                          std::make_unique<ExemptBelowRule>(east, Category::clothing, 10000));
    LLD_CHECK(calculator.tax_cents("north", basket()) == north_before);
    LLD_CHECK(calculator.tax_cents("east", basket()) == 1227);
}

// The edge of the exemption: 99.99 is below 100.00 and pays 0; exactly
// 100.00 is not below, so it pays 8 % (800 cents). A cheap mug is
// general, not clothing, so it is taxed: 500 at 8 % is 40 cents.
LLD_TEST(the_exemption_is_strictly_below_the_threshold) {
    const ExemptBelowRule rule{east, Category::clothing, 10000};
    LLD_CHECK(rule.tax_cents({"scarf", Category::clothing, 9999, 1}) == 0);
    LLD_CHECK(rule.tax_cents({"jacket", Category::clothing, 10000, 1}) == 800);
    // Only the named category is exempt.
    LLD_CHECK(rule.tax_cents({"mug", Category::general, 500, 1}) == 40);
}

// Rounding at 10 % (south's general rate): 5 cents gives 0.5 cents of
// tax, which rounds up to 1; 4 cents gives 0.4, which rounds down to 0.
// In tax_at: (5 * 1000 + 5000) / 10000 = 1, (4 * 1000 + 5000) / 10000 = 0.
LLD_TEST(tax_is_rounded_half_up_per_line) {
    const RateRule rule{south};
    LLD_CHECK(rule.tax_cents({"pen", Category::general, 5, 1}) == 1);   // 0.5 cents
    LLD_CHECK(rule.tax_cents({"clip", Category::general, 4, 1}) == 0);  // 0.4 cents
}

// Each kind of bad input throws instead of being taxed as zero: an unknown
// region, a region added twice, a null rule, a negative rate, and a line
// with quantity 0.
LLD_TEST(bad_input_is_refused) {
    TaxCalculator calculator = two_regions();
    LLD_CHECK_THROWS(calculator.tax_cents("nowhere", basket()), std::out_of_range);
    LLD_CHECK_THROWS(calculator.add_region("north", std::make_unique<RateRule>(north)),
                     std::invalid_argument);
    LLD_CHECK_THROWS(calculator.add_region("west", nullptr), std::invalid_argument);
    LLD_CHECK_THROWS(
        RateRule(Rates{.food_bp = -1, .books_bp = 0, .clothing_bp = 0, .general_bp = 0}),
        std::invalid_argument);
    const RateRule rule{north};
    LLD_CHECK_THROWS(rule.tax_cents({"ghost", Category::food, 100, 0}), std::invalid_argument);
}
// [/snippet:tests]
