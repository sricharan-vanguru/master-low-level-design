// FLAWED (intentional), CPP-01: every member is public, so nothing protects
// the rule "copies on loan never exceed the total". No undefined behaviour;
// the program simply reaches a state the library says is impossible.
// Compiled but never run as a test. Corrected version: cpp/classes/book.
#include <iostream>
#include <string>

// [snippet:public-book]
// A book as three loose fields. `struct` means every member is public: any
// code that can see a Book can read or overwrite any of the three. The
// rule "0 <= copies_on_loan <= copies_total" exists only in people's heads;
// nothing in the type mentions it, so nothing enforces it.
struct Book {
    std::string title;
    int copies_total = 0;    // "= 0" gives a starting value if none is given
    int copies_on_loan = 0;
};

// Lends one copy of `book`. `Book&` is a reference: the function works on
// the caller's own Book, not a copy, so the change is seen by the caller.
// Every caller must remember the rule. This one forgot: it never checks
// that a copy is free, so it happily counts a loan of a copy that is not
// on the shelf. The bug is here, but the struct is what lets it happen.
void lend_copy(Book& book) {
    ++book.copies_on_loan;  // adds 1 whether or not a copy is available
}
// [/snippet:public-book]

int main() {
    // [snippet:misuse]
    // The braces fill the fields in order: title "Design Patterns",
    // copies_total 2, copies_on_loan 0. So far the book is valid.
    Book book{"Design Patterns", 2, 0};
    lend_copy(book);          // 1 on loan of 2: still fine
    lend_copy(book);          // 2 on loan of 2: every copy is out
    lend_copy(book);          // a third loan of a two-copy book: 3 of 2, rule broken
    book.copies_total = -1;   // nothing prevents this either: a public field takes any int
    // Now the book claims 3 copies on loan out of -1. Nothing crashed and
    // nothing complained; the wrong numbers just sit there until some later
    // code (a report, a stock check) trips over them.
    // [/snippet:misuse]
    std::cout << book.copies_on_loan << " on loan of " << book.copies_total << '\n';
}
