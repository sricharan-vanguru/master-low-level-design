// FLAWED EXAMPLE (CPP-12): a reference into a vector, kept across
// push_back. Compiled to show that it builds without warnings; never run.
//
// Ownership: main owns the vector. Thread safety: single-threaded.
#include <iostream>
#include <string>
#include <vector>

struct Member {
    std::string id;
    std::string name;
};

int main() {
    // [snippet:dangling]
    // A vector with one member. Its capacity (room before it must grow) is
    // typically exactly 1 here, but the standard does not promise that.
    std::vector<Member> members{{"M-1001", "Ada Lovelace"}};
    // `first` is not a copy: it is another name for the element that sits
    // inside the vector's block of memory.
    const Member& first = members.front();  // refers into the vector's buffer

    members.push_back({"M-1002", "Alan Turing"});  // may reallocate: the
                                                   // buffer `first` refers to
                                                   // can be freed here

    // If push_back needed more room, it got a new block, put the old member
    // and the new one in it, and freed the old block. `first` was not told: it
    // still refers to where the first member USED to be. Reading through it
    // is undefined behaviour; it may print the name, garbage, or crash.
    // The fix is to look the member up again after the push_back, or to
    // store a position (as MemberIndex does) instead of a reference.
    std::cout << first.name << '\n';  // BUG: undefined behaviour if it did
    // [/snippet:dangling]
}
