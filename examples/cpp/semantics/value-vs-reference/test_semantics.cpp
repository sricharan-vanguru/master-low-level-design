#include "notice.hpp"
#include "shelf.hpp"

#include <lld_test.hpp>

#include <string>

using lld::semantics::add_classics;
using lld::semantics::count_long_titles;
using lld::semantics::describe;
using lld::semantics::describe_copy;
using lld::semantics::OverdueNotice;
using lld::semantics::Shelf;
using lld::semantics::size_after_adding_draft;

// [snippet:tests]
// LLD_TEST and LLD_CHECK_EQ come from the site's test header lld_test.hpp
// (explained with the first lesson's tests). size() returns std::size_t,
// an unsigned type, so the expected values are written std::size_t{1} to
// compare like with like.

// A copy, then a change to the copy: the original must still hold 1 title.
LLD_TEST(copy_is_independent) {
    Shelf original;
    original.add("Persuasion");
    Shelf copy = original;
    copy.add("Emma");
    LLD_CHECK_EQ(original.size(), std::size_t{1});
    LLD_CHECK_EQ(copy.size(), std::size_t{2});
}

// A function that takes Shelf& must change the caller's object.
LLD_TEST(reference_changes_the_original) {
    Shelf shelf;
    add_classics(shelf);
    LLD_CHECK_EQ(shelf.size(), std::size_t{2});
}

// The function sees 1 title (its copy plus "Draft"), the caller still 0.
LLD_TEST(by_value_parameter_leaves_caller_unchanged) {
    Shelf shelf;
    LLD_CHECK_EQ(size_after_adding_draft(shelf), std::size_t{1});
    LLD_CHECK_EQ(shelf.size(), std::size_t{0});
}

// Pins down slicing: the same object gives the derived text through a
// reference and the base text through a by-value copy.
LLD_TEST(passing_by_value_slices_a_derived_object) {
    const OverdueNotice overdue;
    LLD_CHECK_EQ(describe(overdue), std::string("Your loan is overdue"));
    LLD_CHECK_EQ(describe_copy(overdue), std::string("Library notice"));
}
// [/snippet:tests]

LLD_TEST(count_long_titles_uses_minimum_length) {
    Shelf shelf;
    shelf.add("Emma");
    shelf.add("Middlemarch");
    LLD_CHECK_EQ(count_long_titles(shelf, 4), std::size_t{2});
    LLD_CHECK_EQ(count_long_titles(shelf, 5), std::size_t{1});
}
