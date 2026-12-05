// PRC-08 task 1: characterization tests. They pin what receipt() prints
// today, right or wrong, so that a refactoring that changes any character
// fails. The same file is built against start/ and against solution/.
#include "lld_test.hpp"
#include "receipt.hpp"

#include <stdexcept>
#include <string>

using namespace prc_refactor_receipt;

LLD_TEST(prints_each_line_then_the_totals) {
    LLD_CHECK_EQ(receipt({{"Tea", 250, 2}, {"Mug", 899, 1}}, ""),
                 std::string("Tea x2  5.00\n"
                             "Mug x1  8.99\n"
                             "Items: 3\n"
                             "Subtotal  13.99\n"
                             "Total  13.99\n"
                             "of which VAT  2.33\n"));
}

LLD_TEST(three_for_two_and_save10) {
    // 7 biscuits: two full groups of three, so two are free.
    LLD_CHECK_EQ(receipt({{"Biscuits", 120, 7}}, "SAVE10"),
                 std::string("Biscuits x7  6.00\n"
                             "Items: 7\n"
                             "Subtotal  6.00\n"
                             "Discount  -0.60\n"
                             "Total  5.40\n"
                             "of which VAT  0.90\n"));
}

LLD_TEST(save10_rounds_the_discount_down) {
    LLD_CHECK_EQ(receipt({{"Pen", 1999, 1}}, "SAVE10"),
                 std::string("Pen x1  19.99\n"
                             "Items: 1\n"
                             "Subtotal  19.99\n"
                             "Discount  -1.99\n"
                             "Total  18.00\n"
                             "of which VAT  3.00\n"));
}

LLD_TEST(fiveoff_needs_a_subtotal_of_twenty_pounds) {
    LLD_CHECK_EQ(receipt({{"Book", 2000, 1}}, "FIVEOFF"),
                 std::string("Book x1  20.00\n"
                             "Items: 1\n"
                             "Subtotal  20.00\n"
                             "Discount  -5.00\n"
                             "Total  15.00\n"
                             "of which VAT  2.50\n"));
    LLD_CHECK_EQ(receipt({{"Book", 1999, 1}}, "FIVEOFF"),
                 std::string("Book x1  19.99\n"
                             "Items: 1\n"
                             "Subtotal  19.99\n"
                             "Total  19.99\n"
                             "of which VAT  3.33\n"));
}

LLD_TEST(an_unknown_coupon_is_reported_after_the_lines) {
    // Coupon codes are case-sensitive today: "save10" is not SAVE10.
    LLD_CHECK_EQ(receipt({{"Tea", 250, 1}}, "save10"),
                 std::string("Tea x1  2.50\n"
                             "Coupon save10 not recognised\n"
                             "Items: 1\n"
                             "Subtotal  2.50\n"
                             "Total  2.50\n"
                             "of which VAT  0.41\n"));
}

LLD_TEST(small_amounts_keep_two_digits_of_pence) {
    LLD_CHECK_EQ(receipt({{"Sweet", 5, 1}}, ""),
                 std::string("Sweet x1  0.05\n"
                             "Items: 1\n"
                             "Subtotal  0.05\n"
                             "Total  0.05\n"
                             "of which VAT  0.00\n"));
}

LLD_TEST(an_empty_cart_prints_zero_totals) {
    LLD_CHECK_EQ(receipt({}, ""), std::string("Items: 0\n"
                                              "Subtotal  0.00\n"
                                              "Total  0.00\n"
                                              "of which VAT  0.00\n"));
}

LLD_TEST(refuses_a_bad_quantity_or_price) {
    LLD_CHECK_THROWS(receipt({{"Tea", 250, 0}}, ""), std::invalid_argument);
    LLD_CHECK_THROWS(receipt({{"Tea", -1, 1}}, ""), std::invalid_argument);
    // The bad line is refused even after good lines.
    LLD_CHECK_THROWS(receipt({{"Mug", 899, 1}, {"Tea", 250, -2}}, ""), std::invalid_argument);
}
