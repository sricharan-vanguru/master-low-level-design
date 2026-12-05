#include "lockers.hpp"

#include <lld_test.hpp>

#include <optional>
#include <set>
#include <vector>

using namespace std::chrono_literals;
using lockers::choose_compartment;
using lockers::Compartment;
using lockers::is_expired;
using lockers::Reservation;
using lockers::Size;

namespace {
const std::vector<Compartment> bank{
    {1, Size::small}, {2, Size::medium}, {3, Size::medium}, {4, Size::large}};
}

// [snippet:unit-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and the test goes on to its next check. They
// come from the site's small test header, lld_test.hpp. The bank used
// here is {1 small, 2 medium, 3 medium, 4 large}, defined above.
// `{}` as the second argument is an empty set: nothing is occupied.
// Comparing a std::optional<int> with 1 is true only if it holds 1.

// With everything free, each size gets the first compartment of exactly
// its own size.
LLD_TEST(a_parcel_gets_the_smallest_size_it_fits) {
    LLD_CHECK(choose_compartment(bank, {}, Size::small) == 1);
    LLD_CHECK(choose_compartment(bank, {}, Size::medium) == 2);
    LLD_CHECK(choose_compartment(bank, {}, Size::large) == 4);
}

// With 1 taken, the next best is medium compartment 2; with 1, 2, and 3
// taken, only the large one is left, and a small parcel may use it.
LLD_TEST(a_small_parcel_moves_up_a_size_when_the_small_ones_are_taken) {
    LLD_CHECK(choose_compartment(bank, {1}, Size::small) == 2);
    LLD_CHECK(choose_compartment(bank, {1, 2, 3}, Size::small) == 4);
}

// Free compartments that are too small do not count: with 4 taken, a
// large parcel gets nothing, even though 1, 2, and 3 are free.
LLD_TEST(a_parcel_never_goes_in_a_compartment_too_small_for_it) {
    LLD_CHECK(choose_compartment(bank, {4}, Size::large) == std::nullopt);
    LLD_CHECK(choose_compartment(bank, {1, 2, 3, 4}, Size::small) == std::nullopt);
}

// Compartment 3 comes first in this list, but 2 must still win: the rule
// is the lowest number, not the first one found.
LLD_TEST(among_equal_sizes_the_lowest_number_wins_whatever_the_order) {
    const std::vector<Compartment> shuffled{{3, Size::medium}, {2, Size::medium}};
    LLD_CHECK(choose_compartment(shuffled, {}, Size::medium) == 2);
}

// Both sides of the deadline, and the deadline itself. 1000min is a
// std::chrono::minutes value of 1000, written with a literal suffix from
// std::chrono_literals (the `using namespace` at the top of the file).
LLD_TEST(a_code_expires_exactly_at_its_deadline) {
    const Reservation r{"ABC234", 1, 1000min};
    LLD_CHECK(!is_expired(r, 999min));
    LLD_CHECK(is_expired(r, 1000min));
    LLD_CHECK(is_expired(r, 1001min));
}

// static_assert is checked by the compiler, not when the tests run: if
// hold_time stops being 72 hours, this file does not compile.
static_assert(lockers::hold_time == 72h);
// [/snippet:unit-tests]
