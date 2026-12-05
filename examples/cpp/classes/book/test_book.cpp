#include "book.hpp"
#include "loan_allowance.hpp"

#include <lld_test.hpp>

#include <stdexcept>

using lld::classes::Book;
using lld::classes::LoanAllowance;

// [snippet:tests]
// The test helpers come from the site's small test header, lld_test.hpp:
// - LLD_TEST(name) { ... } defines one test. The test program runs every
//   LLD_TEST it contains; the name says what the test proves.
// - LLD_CHECK(condition) records a failure if the condition is false.
// - LLD_CHECK_EQ(actual, expected) records a failure, and prints both
//   values, if they are not equal.
// - LLD_CHECK_THROWS(expression, type) records a failure unless running
//   the expression throws an exception of that type.
// A failed check does not stop the test; the next check still runs.

// A fresh book with 3 copies: nothing is on loan, so all 3 are available,
// and the title given to the constructor is the one stored.
LLD_TEST(new_book_has_every_copy_available) {
    const Book book({"isbn-1", "Refactoring"}, 3);
    LLD_CHECK_EQ(book.copies_available(), 3);
    // title() returns a const reference to the stored std::string. == on two
    // std::strings compares the characters, and LLD_CHECK_EQ prints both
    // if they differ.
    LLD_CHECK_EQ(book.title(), std::string("Refactoring"));
}

// The edge at the top: a one-copy book lends once, then refuses. The last
// check proves the refused call changed nothing (still 0, not -1).
LLD_TEST(cannot_lend_more_copies_than_exist) {
    Book book({"isbn-1", "Refactoring"}, 1);
    LLD_CHECK(book.lend_copy());   // the only copy goes out: true
    LLD_CHECK(!book.lend_copy());  // `!` means "not": passes when lend_copy returns false
    LLD_CHECK_EQ(book.copies_available(), 0);
}

// The edge at the bottom: returning when nothing is on loan is refused,
// and the book still shows its 1 copy available, not 2.
LLD_TEST(cannot_return_a_copy_that_was_not_lent) {
    Book book({"isbn-1", "Refactoring"}, 1);
    LLD_CHECK(!book.return_copy());
    LLD_CHECK_EQ(book.copies_available(), 1);
}

// Each line tries to build a Book that would break the invariant (an
// empty title, then zero copies) and passes only if the constructor throws
// std::invalid_argument. The temporary Book is never created.
LLD_TEST(constructor_rejects_invalid_books) {
    LLD_CHECK_THROWS(Book({"isbn-1", ""}, 1), std::invalid_argument);
    LLD_CHECK_THROWS(Book({"isbn-1", "Refactoring"}, 0), std::invalid_argument);
}
// [/snippet:tests]

LLD_TEST(lend_and_return_round_trip) {
    Book book({"isbn-1", "Refactoring"}, 2);
    LLD_CHECK(book.lend_copy());
    LLD_CHECK(book.return_copy());
    LLD_CHECK_EQ(book.copies_available(), 2);
}

LLD_TEST(allowance_stops_at_limit) {
    LoanAllowance allowance(2);
    LLD_CHECK(allowance.record_loan());
    LLD_CHECK(allowance.record_loan());
    LLD_CHECK(!allowance.can_borrow());
    LLD_CHECK(!allowance.record_loan());
    LLD_CHECK_EQ(allowance.held(), 2);
}

LLD_TEST(allowance_cannot_go_below_zero) {
    LoanAllowance allowance(1);
    LLD_CHECK(!allowance.record_return());
    LLD_CHECK_EQ(allowance.held(), 0);
}

LLD_TEST(allowance_with_zero_limit_never_lends) {
    LoanAllowance allowance(0);
    LLD_CHECK(!allowance.record_loan());
}

LLD_TEST(allowance_rejects_negative_limit) {
    LLD_CHECK_THROWS(LoanAllowance(-1), std::invalid_argument);
}
