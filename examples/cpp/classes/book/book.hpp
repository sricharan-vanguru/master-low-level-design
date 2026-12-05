// CPP-01 example: a class that protects its own rules.
//
// Ownership: Book owns its strings by value. The accessors return const
// references that stay valid while the Book is alive and unmodified.
// Thread safety: none; use a Book from one thread at a time.
#pragma once

#include <string>

namespace lld::classes {

// [snippet:book-details]
// Plain data with no rule linking its members, so a struct is enough.
// Any ISBN string and any title string make a sensible BookDetails on
// their own, so there is nothing to protect: the members are public (the
// default for a struct) and callers fill them in directly, for example
// BookDetails{"978-0201633610", "Design Patterns"}. Checking that the title
// is not empty is Book's job, because that rule belongs to a lendable book.
struct BookDetails {
    std::string isbn;
    std::string title;
};
// [/snippet:book-details]

// [snippet:book]
// One book in the library's stock: its details, how many copies the
// library owns, and how many are out on loan. The class's job is to keep
// the numbers sensible, which it can do because the numbers are private
// and the only way to change them is through lend_copy and return_copy.
//
// Invariant (a rule that is true for every Book, at every moment a caller
// can see it): the title is not empty, copies_total_ >= 1, and
// 0 <= copies_on_loan_ <= copies_total_.
class Book {
public:
    // Everything under `public:` is the interface: what other code may call.
    //
    // The constructor builds a Book from its details and its number of
    // copies, with nothing on loan yet. Throws std::invalid_argument if the
    // title is empty or copies < 1, so a Book that breaks the invariant is
    // never created. `details` is taken by value and moved into the Book
    // (see book.cpp).
    Book(BookDetails details, int copies);

    // Read-only accessors. `const std::string&` hands back a reference to
    // the Book's own string, so nothing is copied, and `const` stops the
    // caller from changing it through that reference. The `const` after
    // the brackets promises the call does not change the Book; noexcept
    // promises it never throws; [[nodiscard]] warns if the result is
    // ignored (see the idiom reference in "Reading the examples").
    [[nodiscard]] const std::string& isbn() const noexcept { return details_.isbn; }
    [[nodiscard]] const std::string& title() const noexcept { return details_.title; }
    [[nodiscard]] int copies_total() const noexcept { return copies_total_; }
    // Worked out when asked, not stored: total minus on loan. Storing it
    // too would add a second rule (the numbers must add up) to keep true.
    [[nodiscard]] int copies_available() const noexcept {
        return copies_total_ - copies_on_loan_;
    }

    // The only two ways to change the loan count. Each checks the
    // invariant before touching anything, so a refused call leaves the
    // Book exactly as it was.
    // Lends one copy. Returns false, and changes nothing, if none is available.
    bool lend_copy();
    // Takes one copy back. Returns false, and changes nothing, if none is on loan.
    bool return_copy();

private:
    // Everything under `private:` can be named only inside Book's own
    // member functions. Outside code that writes book.copies_on_loan_
    // does not compile, so no caller can break the invariant.
    BookDetails details_;
    int copies_total_;        // set by the constructor, never changed afterwards
    int copies_on_loan_ = 0;  // "= 0": every new Book starts with nothing on loan
};
// [/snippet:book]

}  // namespace lld::classes
