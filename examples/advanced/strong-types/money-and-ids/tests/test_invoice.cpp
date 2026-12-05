#include "invoice.hpp"

#include <lld_test.hpp>

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <unordered_map>

using pay::Currency;
using pay::Discount;
using pay::Money;
using pay::Quantity;

namespace {

Money eur(std::int64_t cents) { return Money::from_minor(cents, Currency::eur); }

pay::Invoice empty_invoice() {
    return pay::Invoice(pay::InvoiceId{1}, pay::CustomerId{2}, Currency::eur);
}

}  // namespace

// [snippet:rule-tests]
// The same test macros as in test_money.cpp, and the same eur(cents)
// helper, defined above these tests.

// Quantity{0} and Quantity{-3} throw from the constructor: such a Quantity
// never exists. 1, the smallest valid count, is accepted.
LLD_TEST(a_quantity_is_at_least_one) {
    LLD_CHECK_EQ(Quantity{1}.count(), 1);
    LLD_CHECK_THROWS(Quantity{0}, std::invalid_argument);
    LLD_CHECK_THROWS(Quantity{-3}, std::invalid_argument);
}

// Just outside each end of 0 to 10000 is refused; each end itself is
// accepted, and 100% off leaves nothing to pay.
LLD_TEST(a_discount_is_between_none_and_all) {
    LLD_CHECK_THROWS(Discount::basis_points(-1), std::invalid_argument);
    LLD_CHECK_THROWS(Discount::basis_points(10'001), std::invalid_argument);
    LLD_CHECK(Discount::basis_points(0) == Discount::none());
    LLD_CHECK(Discount::basis_points(10'000).apply_to(eur(1'999)) == eur(0));
}

// At 50%, EUR 0.05 gives an exact discount of 2.5 cents: it rounds to 3,
// leaving 2. The 12.5% case is the demo's invoice. The last check uses the
// largest amount there is, which would overflow if apply_to multiplied
// the whole amount by the basis points.
LLD_TEST(a_discount_rounds_half_away_from_zero) {
    const Discount half = Discount::basis_points(5'000);
    LLD_CHECK(half.apply_to(eur(5)) == eur(2));    // 2.5 off rounds to 3
    LLD_CHECK(half.apply_to(eur(-5)) == eur(-2));  // a credit rounds the same way
    LLD_CHECK(Discount::basis_points(1'250).apply_to(eur(1'622)) == eur(1'419));
    const Money most = eur(std::numeric_limits<std::int64_t>::max());
    LLD_CHECK(Discount::basis_points(10'000).apply_to(most) == eur(0));  // no overflow
}
// [/snippet:rule-tests]

LLD_TEST(discounts_print_as_percentages) {
    LLD_CHECK_EQ(to_string(Discount::basis_points(1'250)), "12.5%");
    LLD_CHECK_EQ(to_string(Discount::basis_points(1'205)), "12.05%");
    LLD_CHECK_EQ(to_string(Discount::basis_points(1'225)), "12.25%");
    LLD_CHECK_EQ(to_string(Discount::none()), "0%");
}

// [snippet:invoice-tests]
// empty_invoice(), defined above these tests, returns a new euro invoice
// with no lines.

// 3 * 499 + 125 = 1622, and no discount leaves the total the same.
LLD_TEST(an_invoice_adds_up_its_lines) {
    pay::Invoice invoice = empty_invoice();
    invoice.add_line("Notebook", Quantity{3}, eur(499));
    invoice.add_line("Pen", Quantity{1}, eur(125));
    LLD_CHECK(invoice.subtotal() == eur(1'622));
    LLD_CHECK(invoice.total(Discount::none()) == eur(1'622));
}

// The strong guarantee, checked: after one good line, two calls that throw
// (a yen price, and a total too large for std::int64_t) leave exactly the
// one line and its subtotal of 1497.
LLD_TEST(a_rejected_line_leaves_the_invoice_unchanged) {
    pay::Invoice invoice = empty_invoice();
    invoice.add_line("Notebook", Quantity{3}, eur(499));
    LLD_CHECK_THROWS(invoice.add_line("Tea", Quantity{2}, Money::from_minor(300, Currency::jpy)),
                     pay::CurrencyMismatch);
    // 2 * max does not fit, so the multiplication in add_line throws.
    const Money most = eur(std::numeric_limits<std::int64_t>::max());
    LLD_CHECK_THROWS(invoice.add_line("Gold", Quantity{2}, most), std::overflow_error);
    LLD_CHECK_EQ(invoice.lines().size(), std::size_t{1});
    LLD_CHECK(invoice.subtotal() == eur(1'497));
}
// [/snippet:invoice-tests]

LLD_TEST(ids_work_as_hash_keys) {
    std::unordered_map<pay::CustomerId, int> open_invoices;
    ++open_invoices[pay::CustomerId{42}];
    ++open_invoices[pay::CustomerId{42}];
    ++open_invoices[pay::CustomerId{7}];
    LLD_CHECK_EQ(open_invoices.size(), std::size_t{2});
    LLD_CHECK_EQ(open_invoices.at(pay::CustomerId{42}), 2);
}
