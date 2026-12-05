#include <stdexcept>

#include "before.hpp"
#include "format.hpp"
#include "invoicing.hpp"
#include "lld_test.hpp"

namespace {
TaxRates standard_rates() {
    TaxRates rates;
    rates.set("DE", 19);
    rates.set("IE", 23);
    return rates;
}
}  // namespace

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from the
// site's small test header, lld_test.hpp. standard_rates(), defined above
// this snippet, returns a TaxRates with DE at 19% and IE at 23%.

// Builds invoices directly (no TaxRates needed) and checks the sums.
// 2 x 1250 + 4000 = 6500 cents; 23% of 6500 is exactly 1495. The second
// invoice needs rounding: 19% of 1999 is 379.81 cents, which rounds to 380.
LLD_TEST(totals_add_the_lines_and_round_the_tax) {
    Invoice invoice{1, "Ana Byrne", 23};
    invoice.add_line({"Brake pads", 2, 1250});
    invoice.add_line({"Labour (1 hour)", 1, 4000});
    LLD_CHECK(invoice.subtotal_cents() == 6500);
    LLD_CHECK(invoice.tax_cents() == 1495);
    LLD_CHECK(invoice.total_cents() == 7995);

    Invoice chain{2, "Ben Okafor", 19};
    chain.add_line({"Chain", 1, 1999});
    LLD_CHECK(chain.tax_cents() == 380);  // 379.81 cents, rounded to the nearest cent
}

// The bug from the old design, tested on the new one: an invoice made
// before a rate change keeps 23%, and only the one made after gets 21%.
// `rates` is not const here because the test changes it.
LLD_TEST(an_issued_invoice_keeps_its_rate) {
    TaxRates rates = standard_rates();
    Invoicing invoicing{rates};
    const Invoice first = invoicing.create({"Ana Byrne", "ana@example.com", "IE"});
    rates.set("IE", 21);
    const Invoice second = invoicing.create({"Ana Byrne", "ana@example.com", "IE"});
    LLD_CHECK(first.tax_percent() == 23);
    LLD_CHECK(second.tax_percent() == 21);
}

// "XX" has no rate, so the second create throws std::out_of_range. The
// next successful create still gets number 2, which proves that the failed
// call did not use up a number. (void) says the result is ignored on
// purpose; create is [[nodiscard]].
LLD_TEST(numbers_follow_on_and_a_failed_create_uses_none) {
    const TaxRates rates = standard_rates();
    Invoicing invoicing{rates};
    LLD_CHECK(invoicing.create({"A", "a@example.com", "DE"}).number() == 1);
    LLD_CHECK_THROWS((void)invoicing.create({"B", "b@example.com", "XX"}), std::out_of_range);
    LLD_CHECK(invoicing.create({"C", "c@example.com", "DE"}).number() == 2);
}

// A rate of 101% and a line with quantity 0 are both refused, and the
// refused line was not stored: lines() is still empty.
LLD_TEST(bad_values_are_rejected) {
    TaxRates rates;
    LLD_CHECK_THROWS(rates.set("IE", 101), std::invalid_argument);
    Invoice invoice{1, "Ana Byrne", 23};
    LLD_CHECK_THROWS(invoice.add_line({"Nothing", 0, 100}), std::invalid_argument);
    LLD_CHECK(invoice.lines().empty());
}

// The same invoice made with both designs (Germany, one line, no rate
// change) must print exactly the same text. This shows the new design
// kept the old output while moving the rate into the invoice.
LLD_TEST(both_designs_print_the_same_text_until_a_rate_changes) {
    const Customer ana{"Ana Byrne", "ana@example.com", "DE"};
    before::InvoiceService service;
    const int number = service.create(ana);
    service.add_line(number, {"Chain", 1, 1999});

    const TaxRates rates = standard_rates();
    Invoicing invoicing{rates};
    Invoice invoice = invoicing.create(ana);
    invoice.add_line({"Chain", 1, 1999});

    LLD_CHECK(service.render(number, false) == render_text(invoice));
}
// [/snippet:tests]
