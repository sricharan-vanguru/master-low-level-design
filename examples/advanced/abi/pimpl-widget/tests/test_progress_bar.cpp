// Tests for the current release, widgets 1.1. Whether programs built
// with 1.0 still work is tested by running one, in CMakeLists.txt.

#include "widgets/progress_bar.hpp"

#include <lld_test.hpp>

#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

using widgets::ProgressBar;

// [snippet:abi-checks]
// static_assert(condition) is checked by the compiler: if the condition
// is false, this file does not compile. These three cost nothing at run
// time.
//
// A ProgressBar is one pointer, whatever Impl holds; adding a field to
// Impl cannot change this.
static_assert(sizeof(ProgressBar) == sizeof(std::unique_ptr<int>));  // any unique_ptr will do
// The two traits are true when moving is declared noexcept. When a
// std::vector grows, it moves a copyable element such as this one only if
// moving cannot throw; otherwise it copies it.
static_assert(std::is_nothrow_move_constructible_v<ProgressBar>);
static_assert(std::is_nothrow_move_assignable_v<ProgressBar>);

// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) does the same
// for an equality and prints both values when they differ; and
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type of exception. They come from the site's small test header,
// lld_test.hpp.
//
// Sets up: nothing. Proves: the constants in the 1.1 header and the
// library this test is linked with report the same version.
// Catches a build that compiles this header against another release's
// library.
LLD_TEST(header_and_library_versions_match) {
    const widgets::Version running = widgets::library_version();
    LLD_CHECK_EQ(running.major, widgets::header_major);
    LLD_CHECK_EQ(running.minor, widgets::header_minor);
}
// [/snippet:abi-checks]

// [snippet:behaviour-tests]
// Sets up: a bar of 4 steps, drawn 8 cells wide. Proves: each step fills
// 8 / 4 = 2 cells, from empty to full, with the matching percentage.
LLD_TEST(renders_the_fraction_done) {
    ProgressBar bar(4);
    LLD_CHECK_EQ(bar.render(8), std::string("[........] 0%"));
    bar.advance(1);
    LLD_CHECK_EQ(bar.render(8), std::string("[##......] 25%"));
    bar.advance(3);
    LLD_CHECK_EQ(bar.render(8), std::string("[########] 100%"));
}

// Sets up: a bar of 3 steps, drawn 10 cells wide. Proves: 1 of 3 shows
// 10 / 3 = 3 cells and 33%, both rounded down, and advancing by 50 stops
// at 3 instead of going past the total.
LLD_TEST(rounds_down_and_stops_at_the_total) {
    ProgressBar bar(3);
    bar.advance(1);
    LLD_CHECK_EQ(bar.render(10), std::string("[###.......] 33%"));
    bar.advance(50);
    LLD_CHECK_EQ(bar.done(), 3);
    LLD_CHECK_EQ(bar.render(10), std::string("[##########] 100%"));
}

// Proves: a total of 0, a negative step, and a width of 0 each throw
// std::invalid_argument, and the failed advance left done at 0.
LLD_TEST(rejects_what_it_cannot_show) {
    LLD_CHECK_THROWS(ProgressBar(0), std::invalid_argument);
    ProgressBar bar(2);
    LLD_CHECK_THROWS(bar.advance(-1), std::invalid_argument);
    LLD_CHECK_THROWS((void)bar.render(0), std::invalid_argument);  // (void) silences [[nodiscard]]
    LLD_CHECK_EQ(bar.done(), 0);
}

// Proves: set_label, new in 1.1, puts the label and a space before the
// bar: 1 of 2 steps fills 2 of 4 cells.
LLD_TEST(a_label_comes_before_the_bar) {
    ProgressBar bar(2);
    bar.set_label("copy");
    bar.advance(1);
    LLD_CHECK_EQ(bar.render(4), std::string("copy [##..] 50%"));
}
// [/snippet:behaviour-tests]

// [snippet:value-tests]
// Sets up: a labelled bar and a copy of it. Proves: changing the original
// afterwards does not change the copy (each has its own Impl), and copy
// assignment then brings the copy up to date with the original.
LLD_TEST(a_copy_is_independent) {
    ProgressBar bar(4);
    bar.set_label("a");
    ProgressBar copy = bar;  // the copy constructor
    bar.advance(4);
    bar.set_label("b");
    LLD_CHECK_EQ(copy.render(4), std::string("a [....] 0%"));
    copy = bar;  // copy assignment: replaces the copy's Impl
    LLD_CHECK_EQ(copy.render(4), std::string("b [####] 100%"));
}

// Proves: a move hands the state to the new bar (done is still 1), and
// the moved-from bar, which now holds no Impl, can be given a new value
// by assignment and then used normally.
LLD_TEST(a_moved_from_bar_can_be_assigned_to) {
    ProgressBar bar(2);
    bar.advance(1);
    ProgressBar moved = std::move(bar);  // bar keeps a null impl_
    LLD_CHECK_EQ(moved.done(), 1);
    bar = ProgressBar(5);  // the only safe uses: assign to it, or destroy it
    LLD_CHECK_EQ(bar.total(), 5);
}
// [/snippet:value-tests]
