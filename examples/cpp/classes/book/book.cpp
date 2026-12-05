#include "book.hpp"

#include <stdexcept>
#include <utility>

namespace lld::classes {

// [snippet:book-impl]
// `Book::` says these are Book's member functions, declared in book.hpp.
//
// The constructor. The part after the colon is the member initializer
// list: it gives each member its starting value before the body runs.
// `details` is the constructor's own object (it was passed by value), so
// std::move hands its strings over to details_ instead of copying them
// again; `details` is not used afterwards. copies_on_loan_ is not listed,
// so it takes its default of 0 from the class. The body then checks the
// invariant. If a check fails, `throw` leaves the constructor with an
// exception, and an object whose constructor throws is never created:
// the caller gets no Book at all, never a broken one.
Book::Book(BookDetails details, int copies)
    : details_(std::move(details)), copies_total_(copies) {
    if (details_.title.empty()) throw std::invalid_argument("a book needs a title");
    if (copies_total_ < 1) throw std::invalid_argument("a book needs at least one copy");
}

// Check first, then change. If every copy is already out, `return false`
// leaves at once and the count is untouched. Otherwise one more copy goes
// out, and copies_on_loan_ is still at most copies_total_.
bool Book::lend_copy() {
    if (copies_on_loan_ == copies_total_) return false;
    ++copies_on_loan_;
    return true;
}

// The mirror image: refuse when nothing is on loan, so the count can
// never go below 0.
bool Book::return_copy() {
    if (copies_on_loan_ == 0) return false;
    --copies_on_loan_;
    return true;
}
// [/snippet:book-impl]

}  // namespace lld::classes
