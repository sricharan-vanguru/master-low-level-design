// CPP-12 example: using the member index and the waitlist.
//
// Ownership: main owns both objects.
// Thread safety: single-threaded.
#include "member_index.hpp"
#include "waitlist.hpp"

#include <iostream>

using lld::containers::Member;
using lld::containers::MemberIndex;
using lld::containers::Waitlist;

int main() {
    // [snippet:usage]
    MemberIndex index;
    // Each {"id", "name"} builds a Member to pass to add.
    index.add({"M-1001", "Ada Lovelace"});
    index.add({"M-1002", "Alan Turing"});
    index.add({"M-1003", "Grace Hopper"});
    index.add({"M-1004", "Ada Yonath"});
    // M-1002 is already taken, so this add is refused and returns false.
    const bool added_again = index.add({"M-1002", "Someone Else"});

    // std::boolalpha makes the stream print a bool as true/false, not 1/0.
    std::cout << "duplicate ID added: " << std::boolalpha << added_again << '\n';
    // Declares `member` inside the if: the body runs only if the pointer is
    // not null, and `member` cannot be used outside it by mistake.
    if (const Member* member = index.find("M-1003")) {
        std::cout << "M-1003 is " << member->name << '\n';
    }
    std::cout << "names starting with \"Ada\":";
    // names_starting_with returns a temporary vector; the range-for keeps it
    // alive until the loop ends, so the references are safe.
    for (const Member& member : index.names_starting_with("Ada")) {
        std::cout << ' ' << member.id;
    }
    std::cout << '\n';

    Waitlist waitlist;
    waitlist.join("M-1004");
    waitlist.join("M-1001");
    waitlist.join("M-1004");  // already waiting: ignored
    // Each pass calls next(). The loop goes on while the optional it returns
    // holds a value; *next is the ID inside it. When the waitlist is empty,
    // next() returns std::nullopt, which counts as false, and the loop ends.
    while (const auto next = waitlist.next()) {
        std::cout << "next on the waitlist: " << *next << '\n';
    }
    // [/snippet:usage]
}
