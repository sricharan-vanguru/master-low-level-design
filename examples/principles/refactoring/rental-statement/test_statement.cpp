#include <stdexcept>
#include <string>

#include "hire.hpp"
#include "lld_test.hpp"
#include "v1.hpp"
#include "v2.hpp"
#include "v3.hpp"

namespace {
const Tool drill{"drill", Category::power, 1500};
const Tool ladder{"ladder", Category::hand, 800};
const Tool digger{"mini digger", Category::heavy, 12000};

Customer kim() {
    return {"Kim", {{drill, 3}, {ladder, 9}, {digger, 1}}};
}
}  // namespace

// [snippet:pin]
// Step 1: pin today's behaviour before changing anything. The expected
// text was copied from what the first version printed, then checked by
// hand against the pricing rules.
// Adjacent string literals ("a" "b") are joined into one by the compiler,
// so this is one std::string, one line of the statement per literal.
// kim() and the three Tools are helpers just above this snippet: Kim
// hires a drill (power, 15.00 a day) for 3 days, a ladder (hand, 8.00)
// for 9, and a mini digger (heavy, 120.00) for 1.
const std::string expected_statement =
    "Hire statement for Kim\n"
    "  drill (power), 3 days: 45.00\n"
    "  ladder (hand), 9 days: 56.00\n"
    "  mini digger (heavy), 1 day: 240.00\n"
    "Hire total: 341.00\n"
    "Deposits (refundable): 50.00\n"
    "Amount due: 391.00\n";

// LLD_TEST(name) defines one test. LLD_CHECK_EQ(actual, expected) fails,
// and prints both values, unless they are equal; LLD_CHECK_THROWS(
// expression, type) fails unless the expression throws that type of
// exception. They come from the site's small test header, lld_test.hpp.
// This test proves each version prints exactly the pinned text.
LLD_TEST(every_version_prints_the_pinned_statement) {
    LLD_CHECK_EQ(v1::statement(kim()), expected_statement);
    LLD_CHECK_EQ(v2::statement(kim()), expected_statement);
    LLD_CHECK_EQ(v3::statement(kim()), expected_statement);
}

// FR-5, pinned too: a hire of 0 days is refused by every version.
LLD_TEST(every_version_refuses_a_zero_day_hire) {
    const Customer bad{"Lee", {{drill, 0}}};
    LLD_CHECK_THROWS(v1::statement(bad), std::invalid_argument);
    LLD_CHECK_THROWS(v2::statement(bad), std::invalid_argument);
    LLD_CHECK_THROWS(v3::statement(bad), std::invalid_argument);
}
// [/snippet:pin]

// [snippet:unit-tests]
// After step 2 the rules have names, so they can be tested one by one.
// LLD_CHECK(condition) fails if the condition is false.
// {ladder, 6} is a Hire built on the spot: the ladder for 6 days.
// 6 days is under a week: 6 charged. 7 is one week: 5 charged. 15 is two
// weeks and a day: 5 + 5 + 1 = 11 charged.
LLD_TEST(a_full_week_costs_five_days) {
    LLD_CHECK_EQ(v3::hire_cents({ladder, 6}), 6 * 800);
    LLD_CHECK_EQ(v3::hire_cents({ladder, 7}), 5 * 800);
    LLD_CHECK_EQ(v3::hire_cents({ladder, 15}), 11 * 800);
}

// 1 day of heavy equipment is charged as 2; 3 days are above the minimum,
// so 3 are charged.
LLD_TEST(heavy_equipment_is_charged_for_at_least_two_days) {
    LLD_CHECK_EQ(v3::hire_cents({digger, 1}), 2 * 12000);
    LLD_CHECK_EQ(v3::hire_cents({digger, 3}), 3 * 12000);
}

LLD_TEST(only_power_tools_take_a_deposit) {
    LLD_CHECK_EQ(v3::deposit_cents({drill, 1}), 5000);
    LLD_CHECK_EQ(v3::deposit_cents({ladder, 1}), 0);
    LLD_CHECK_EQ(v3::deposit_cents({digger, 1}), 0);
}

// After step 3 the numbers can be checked without parsing text.
// std::size_t{3} gives 3 the same type as size(), so the two compare
// without a signed/unsigned warning. 34100 = 4500 + 5600 + 24000.
LLD_TEST(the_statement_numbers_add_up) {
    const v3::Statement statement = v3::build_statement(kim());
    LLD_CHECK_EQ(statement.lines.size(), std::size_t{3});
    LLD_CHECK_EQ(statement.hire_total_cents, 34100);
    LLD_CHECK_EQ(statement.deposit_total_cents, 5000);
}

// Step 4: the new feature uses the same rules: the week rule and deposit
// for the drill (5 x 15.00 = 75.00), the heavy minimum for the digger
// (2 x 120.00 = 240.00), and the same refusal of a 0-day hire.
LLD_TEST(a_quote_uses_the_statement_rules) {
    LLD_CHECK(v3::quote(drill, 7) == "drill (power), 7 days: 75.00 plus 50.00 refundable deposit");
    LLD_CHECK(v3::quote(digger, 1) == "mini digger (heavy), 1 day: 240.00");
    LLD_CHECK_THROWS(v3::quote(ladder, 0), std::invalid_argument);
}
// [/snippet:unit-tests]
