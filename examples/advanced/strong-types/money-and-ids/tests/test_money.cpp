#include "money.hpp"

#include <lld_test.hpp>

#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <vector>

using pay::Currency;
using pay::Money;

namespace {

Money eur(std::int64_t cents) { return Money::from_minor(cents, Currency::eur); }

}  // namespace

// [snippet:money-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, LLD_CHECK_EQ(actual, expected) records one and
// prints both values if they differ, and LLD_CHECK_THROWS(expression, type)
// fails unless the expression throws that type of exception. They come
// from the site's small test header, lld_test.hpp. eur(cents), defined
// above these tests, is short for Money::from_minor(cents, Currency::eur).

// Plain arithmetic, including a negative result and the ordering.
LLD_TEST(amounts_in_one_currency_add_and_subtract_exactly) {
    LLD_CHECK(eur(499) + eur(125) == eur(624));
    LLD_CHECK(eur(100) - eur(250) == eur(-150));
    LLD_CHECK(eur(499) * 3 == eur(1'497));
    LLD_CHECK(eur(100) < eur(250));
}

// Each mixed-currency operation throws, except ==, which answers false.
LLD_TEST(two_currencies_do_not_combine_or_compare) {
    const Money yen = Money::from_minor(300, Currency::jpy);
    LLD_CHECK_THROWS(eur(100) + yen, pay::CurrencyMismatch);
    LLD_CHECK_THROWS(eur(100) - yen, pay::CurrencyMismatch);
    LLD_CHECK_THROWS(eur(100) < yen, pay::CurrencyMismatch);
    LLD_CHECK(!(eur(0) == Money::from_minor(0, Currency::usd)));  // == never throws
}

// The edges of std::int64_t: one step past the largest or the smallest
// value throws. The last two checks are results right at the edge, which
// must still work: min - min is 0, and (max / 2) * 2 is max - 1, because
// max is odd.
LLD_TEST(results_that_do_not_fit_throw_instead_of_wrapping) {
    using Limits = std::numeric_limits<std::int64_t>;
    LLD_CHECK_THROWS(eur(Limits::max()) + eur(1), std::overflow_error);
    LLD_CHECK_THROWS(eur(Limits::min()) - eur(1), std::overflow_error);
    LLD_CHECK_THROWS(eur(Limits::max() / 2 + 1) * 2, std::overflow_error);
    // -min does not fit: min is -9223372036854775808, max only ...807.
    LLD_CHECK_THROWS(eur(Limits::min()) * -1, std::overflow_error);
    LLD_CHECK(eur(Limits::min()) - eur(Limits::min()) == eur(0));
    LLD_CHECK(eur(Limits::max() / 2) * 2 == eur(Limits::max() - 1));
}

// One exact example, then the three promises of allocate checked for 6
// amounts and 1 to 7 parts each (42 splits): the right number of parts,
// a sum equal to the amount, and parts that differ by at most one unit.
LLD_TEST(allocate_keeps_every_cent) {
    const std::vector<Money> parts = pay::allocate(eur(1'000), 3);
    // The extra brackets keep the commas in the braces from being read as
    // separate macro arguments.
    LLD_CHECK(parts == (std::vector<Money>{eur(334), eur(333), eur(333)}));

    for (const std::int64_t cents : {0, 1, 7, 1'000, -1'000, 99'999}) {
        for (int count = 1; count <= 7; ++count) {
            const std::vector<Money> split = pay::allocate(eur(cents), count);
            LLD_CHECK_EQ(split.size(), static_cast<std::size_t>(count));
            // std::accumulate adds every part to a starting value of eur(0),
            // using Money's own +.
            LLD_CHECK(std::accumulate(split.begin(), split.end(), eur(0)) == eur(cents));
            // The extra units go to the first parts, so the first and the last
            // part are the largest and the smallest (or the other way round,
            // for a negative amount). Checking both directions covers both.
            LLD_CHECK(split.front().minor_units() - split.back().minor_units() <= 1);
            LLD_CHECK(split.back().minor_units() - split.front().minor_units() <= 1);
        }
    }
    LLD_CHECK_THROWS(pay::allocate(eur(100), 0), std::invalid_argument);
}
// [/snippet:money-tests]

LLD_TEST(amounts_print_with_the_currency_minor_digits) {
    LLD_CHECK_EQ(to_string(eur(1'234)), "EUR 12.34");
    LLD_CHECK_EQ(to_string(eur(-5)), "EUR -0.05");
    LLD_CHECK_EQ(to_string(eur(0)), "EUR 0.00");
    LLD_CHECK_EQ(to_string(Money::from_minor(1'200, Currency::jpy)), "JPY 1200");
    LLD_CHECK_EQ(to_string(eur(std::numeric_limits<std::int64_t>::min())),
                 "EUR -92233720368547758.08");
}
