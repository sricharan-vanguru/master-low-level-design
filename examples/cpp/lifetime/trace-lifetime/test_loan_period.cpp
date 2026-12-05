#include "loan_period.hpp"

#include <lld_test.hpp>

#include <stdexcept>
#include <type_traits>

using lld::lifetime::LoanPeriod;

// [snippet:tests]
// LLD_TEST, LLD_CHECK_EQ, and LLD_CHECK_THROWS come from the site's test
// header, lld_test.hpp (the previous lesson's tests explain each one).

// The two edges of the range, 1 and 90, are the values most likely to be
// wrong (a `<` where `<=` was meant), so they are tested directly. Each
// line builds a temporary LoanPeriod and reads its days() back.
LLD_TEST(accepts_the_boundaries) {
    LLD_CHECK_EQ(LoanPeriod(1).days(), 1);
    LLD_CHECK_EQ(LoanPeriod(90).days(), 90);
}

// One step outside each edge (0 and 91), and a negative number. Each
// passes only if constructing the LoanPeriod throws std::out_of_range.
LLD_TEST(rejects_values_outside_the_range) {
    LLD_CHECK_THROWS(LoanPeriod(0), std::out_of_range);
    LLD_CHECK_THROWS(LoanPeriod(91), std::out_of_range);
    LLD_CHECK_THROWS(LoanPeriod(-14), std::out_of_range);
}

// `explicit` is checked by the compiler: an int does not convert implicitly.
// static_assert(condition) fails the build if the condition is false.
// std::is_convertible_v<int, LoanPeriod> asks "can an int silently become
// a LoanPeriod?" and must be false (hence the `!`).
// std::is_constructible_v<LoanPeriod, int> asks "can you build one from an
// int if you write LoanPeriod(14)?" and must be true. Together they prove
// the conversion exists but only when written out.
static_assert(!std::is_convertible_v<int, LoanPeriod>);
static_assert(std::is_constructible_v<LoanPeriod, int>);
// [/snippet:tests]
