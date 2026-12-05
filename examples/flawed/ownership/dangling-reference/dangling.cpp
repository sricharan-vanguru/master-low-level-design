// FLAWED (intentional), CPP-05: a reference that outlives the object it
// refers to. Using `name` below has undefined behaviour, so this program is
// compiled but never run. GCC 11 and Clang 14 accept it without a warning
// under -Wall -Wextra. Corrected version: return or keep the string by value
// (see the lesson).
#include <iostream>
#include <string>

struct Member {
    int id = 0;
    std::string name;
};

Member load_member(int id) { return Member{id, "Ada"}; }

// [snippet:accessor]
// Fine on its own: the reference is valid as long as `member` is.
// It hands back a reference to the name stored inside the caller's
// Member, so nothing is copied. The catch: the result is only as good as
// the Member it came from. The function cannot know how long that is.
const std::string& name_of(const Member& member) { return member.name; }
// [/snippet:accessor]

int main() {
    // [snippet:dangling]
    // load_member returns a temporary Member, destroyed at the end of this
    // statement. `name` is left referring to a string that no longer exists.
    // Step by step: (1) load_member(1) makes a temporary Member, with no
    // variable name; (2) name_of binds its parameter to it and returns a
    // reference to its `name` member; (3) `name` is bound to that returned
    // reference; (4) the semicolon ends the statement, and the temporary
    // Member, with its string, is destroyed. Binding `name` directly to a
    // temporary would have kept the temporary alive; binding it to a
    // reference returned by a function does not.
    const std::string& name = name_of(load_member(1));
    // The bug shows here: this reads a destroyed string. It may print
    // "Ada", print garbage, or crash; nothing about it is guaranteed.
    std::cout << name << '\n';  // undefined behaviour
    // [/snippet:dangling]
}
