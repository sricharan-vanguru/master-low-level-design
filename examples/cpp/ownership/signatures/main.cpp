#include "directory.hpp"

#include <iostream>

using lld::ownership::label;
using lld::ownership::label_or_guest;
using lld::ownership::LoanDesk;
using lld::ownership::make_guest;
using lld::ownership::Member;
using lld::ownership::MemberDirectory;
using lld::ownership::rename;

int main() {
    // [snippet:usage]
    // The directory is created first, so it is destroyed last: it outlives
    // the desk, which is the lifetime rule LoanDesk depends on.
    MemberDirectory directory;      // owns the members
    directory.add(1, "Ada");        // the returned pointers are not needed here
    directory.add(2, "Grace");

    LoanDesk desk(directory);       // borrows the directory
    std::cout << desk.greet(1) << '\n';  // "hello, Ada"

    // Declare and test in one go: the body runs only if find did not
    // return nullptr. `*grace` follows the pointer to the Member itself,
    // which rename and label take by reference.
    if (Member* grace = directory.find(2)) {   // observe, then modify
        rename(*grace, "Grace H.");  // changes the Member stored in the directory
        std::cout << label(*grace) << '\n';  // "#2 Grace H."
    }

    // There is no member 3, so find returns nullptr, and label_or_guest
    // is written to accept that: it prints "guest".
    std::cout << label_or_guest(directory.find(3)) << '\n';  // null is allowed

    directory.remove(1);            // Ada is destroyed here
    // The desk holds a pointer to the directory, not to Ada, so it is
    // still safe to use: it looks member 1 up again and finds nobody.
    std::cout << desk.greet(1) << '\n';  // "no member 1"

    Member guest = make_guest(7);   // the caller owns the returned value
    std::cout << label(guest) << '\n';  // "#7 Guest 7"
    // [/snippet:usage]
}
