#include <vector>

#include "before.hpp"
#include "lld_test.hpp"
#include "pricing.hpp"

// [snippet:tests]
// LLD_TEST(name) defines one test, and LLD_CHECK(condition) records a
// failure if the condition is false. They come from the site's small test
// header, lld_test.hpp.

// The old till and receipt disagree by a cent: one rule, two roundings.
LLD_TEST(the_old_till_and_receipt_disagree) {
    const Item novel{"novel", 1999, Category::book};
    LLD_CHECK(before::till_member_price(novel.price_cents) == 1800);
    LLD_CHECK(before::receipt_member_line(novel) == "novel 19.99 -> 17.99");
}

// For several prices, including tiny ones (1 and 5 cents) and a large one,
// the receipt shows exactly the price the till charges. The expected text
// is built from till_price itself, so the test checks agreement, not one
// particular number.
LLD_TEST(the_till_and_receipt_now_agree) {
    for (const int cents : {1, 5, 1999, 4500, 350, 99999}) {
        const Item item{"x", cents, Category::book};
        LLD_CHECK(receipt_line(item, Customer::member) ==
                  "x " + euros(cents) + " -> " + euros(till_price(item, Customer::member)));
    }
}

// The rounding rule at its edges: a discount of 0.5 of a cent rounds up
// to 1, and 0.4 of a cent rounds down to 0. The comments give the exact
// discount before rounding, in cents.
LLD_TEST(percent_of_rounds_half_a_cent_up) {
    LLD_CHECK(percent_of(1999, 10) == 200);  // 199.9
    LLD_CHECK(percent_of(5, 10) == 1);       // 0.5
    LLD_CHECK(percent_of(4, 10) == 0);       // 0.4
}

// 10% off a 45.00 book (4500 - 450 = 4050), nothing off a cafe item.
// {"atlas", 4500, Category::book} builds a temporary Item in place.
LLD_TEST(students_get_money_off_books_only) {
    LLD_CHECK(student_price({"atlas", 4500, Category::book}) == 4050);
    LLD_CHECK(student_price({"coffee", 350, Category::cafe}) == 350);
}

// Under the cap, 25% of 400 is 100 off. Over it, 25% of 4500 would be
// 1125 off, but the cap allows only 500.
LLD_TEST(staff_discount_is_capped_at_five_euros) {
    LLD_CHECK(staff_price({"coffee", 400, Category::cafe}) == 300);
    LLD_CHECK(staff_price({"atlas", 4500, Category::book}) == 4000);  // 11.25 off, capped at 5.00
}

// Where the old code used the same rounding, the new rules give the same
// answers: merging and splitting changed the structure, not the prices.
// The two prices are chosen so that no discount has a fraction of a cent
// (10% and 25% of 4500 and of 400 are whole numbers), so the old rounding
// down and the new rounding to the nearest cent give the same result.
// Every item is tried with every kind of customer: 2 x 4 = 8 checks.
LLD_TEST(the_new_rules_match_the_old_where_both_round_alike) {
    const std::vector<Item> items{{"atlas", 4500, Category::book}, {"coffee", 400, Category::cafe}};
    for (const Item& item : items) {
        for (const Customer c : {Customer::regular, Customer::member, Customer::student, Customer::staff}) {
            LLD_CHECK(price_for(item, c) == before::price_for(item, c));
        }
    }
}
// [/snippet:tests]
