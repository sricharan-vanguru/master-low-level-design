#include "book.hpp"

#include <iostream>
#include <stdexcept>

namespace {

void print_status(const lld::classes::Book& book) {
    std::cout << "  " << book.copies_available() << " of " << book.copies_total()
              << " available\n";
}

}  // namespace

int main() {
    using lld::classes::Book;
    std::cout << std::boolalpha;

    // [snippet:usage]
    // The inner braces build the BookDetails (isbn, then title); 2 is the
    // number of copies. print_status (above main) prints "N of M available".
    Book book({"978-0201633610", "Design Patterns"}, 2);
    std::cout << book.title() << '\n';
    print_status(book);  // 2 of 2 available

    // lend_copy returns a bool; std::boolalpha (set above) prints it as
    // true or false instead of 1 or 0.
    std::cout << "lend: " << book.lend_copy() << '\n';  // true: 1 on loan
    std::cout << "lend: " << book.lend_copy() << '\n';  // true: 2 on loan
    std::cout << "lend: " << book.lend_copy() << '\n';  // no copy left: false, nothing changes
    print_status(book);  // 0 of 2 available

    std::cout << "return: " << book.return_copy() << '\n';  // true: 1 on loan
    print_status(book);  // 1 of 2 available

    // An empty title breaks the invariant, so the constructor throws.
    // `try` runs the code inside it; if anything there throws a
    // std::invalid_argument, control jumps straight to the matching
    // `catch`, and error.what() is the message given to the throw.
    // `untitled` is never created, so there is no invalid Book to misuse.
    try {
        Book untitled({"978-0000000000", ""}, 1);
    } catch (const std::invalid_argument& error) {
        std::cout << "rejected: " << error.what() << '\n';
    }
    // [/snippet:usage]
}
