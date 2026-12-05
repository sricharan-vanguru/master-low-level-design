// PRC-08 task 1: tests the refactoring made possible. Each rule is checked on
// its own, with numbers, instead of through the whole receipt text.
#include "lld_test.hpp"
#include "receipt.hpp"

#include <stdexcept>

using namespace prc_refactor_receipt;

LLD_TEST(format_pence_pads_the_pence) {
    LLD_CHECK_EQ(format_pence(0), std::string("0.00"));
    LLD_CHECK_EQ(format_pence(5), std::string("0.05"));
    LLD_CHECK_EQ(format_pence(1205), std::string("12.05"));
    LLD_CHECK_EQ(format_pence(1990), std::string("19.90"));
}

LLD_TEST(three_for_two_frees_one_item_per_group_of_three) {
    LLD_CHECK_EQ(line_cost({"Tea", 100, 1}), 100);
    LLD_CHECK_EQ(line_cost({"Tea", 100, 2}), 200);
    LLD_CHECK_EQ(line_cost({"Tea", 100, 3}), 200);
    LLD_CHECK_EQ(line_cost({"Tea", 100, 5}), 400);
    LLD_CHECK_EQ(line_cost({"Tea", 100, 6}), 400);
    LLD_CHECK_EQ(line_cost({"Free sample", 0, 4}), 0);
    LLD_CHECK_THROWS(line_cost({"Tea", 100, 0}), std::invalid_argument);
    LLD_CHECK_THROWS(line_cost({"Tea", -1, 1}), std::invalid_argument);
}

LLD_TEST(coupons_on_their_own) {
    LLD_CHECK_EQ(coupon_discount("SAVE10", 1000), 100);
    LLD_CHECK_EQ(coupon_discount("SAVE10", 9), 0);
    LLD_CHECK_EQ(coupon_discount("FIVEOFF", 1999), 0);
    LLD_CHECK_EQ(coupon_discount("FIVEOFF", 2000), 500);
    LLD_CHECK_EQ(coupon_discount("", 5000), 0);
    LLD_CHECK_EQ(coupon_discount("HALF", 5000), 0);
    LLD_CHECK(is_known_coupon("FIVEOFF"));
    LLD_CHECK(!is_known_coupon("save10"));
}

LLD_TEST(price_cart_gives_the_numbers_without_text) {
    const PricedCart cart = price_cart({{"Biscuits", 120, 7}, {"Mug", 899, 1}}, "FIVEOFF");
    LLD_CHECK_EQ(cart.items, 8);
    LLD_CHECK_EQ(cart.subtotal, 1499);
    LLD_CHECK_EQ(cart.discount, 0);
    LLD_CHECK_EQ(cart.total, 1499);
    LLD_CHECK_EQ(cart.vat, 249);
    LLD_CHECK(cart.unknown_coupon.empty());
    LLD_CHECK_EQ(price_cart({}, "HALF").unknown_coupon, std::string("HALF"));
}
