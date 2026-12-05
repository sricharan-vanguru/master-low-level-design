// CPP-09 flawed example: a class with a destructor but compiler-generated
// copy operations (a Rule of Three violation). Copying it makes two objects
// own the same array, and both delete it: a double free, which is undefined
// behaviour. Compiled to show it compiles without a warning; never run.
//
// Ownership: intended to own `text_` exclusively, but the generated copy
// shares it. Thread safety: none.
#include <cstring>
#include <iostream>

namespace {

// [snippet:double-free]
// FLAWED. A title that keeps its own copy of the characters in an array it
// allocates with new[] and frees with delete[]. The constructor and the
// destructor are each correct; the bug is in the copy the compiler writes.
class Title {
public:
    // new char[strlen(text) + 1] allocates room for the characters plus the
    // '\0' that ends every C string; strcpy copies them, '\0' included.
    explicit Title(const char* text) : text_(new char[std::strlen(text) + 1]) {
        std::strcpy(text_, text);
    }
    // Frees the array. Correct for one owner, but every Title runs it, so
    // two Titles holding the same pointer would free the same array twice.
    ~Title() { delete[] text_; }
    // No copy constructor or copy assignment declared, so the compiler
    // generates ones that copy the pointer, not the characters.

    [[nodiscard]] const char* c_str() const noexcept { return text_; }

private:
    char* text_;  // owns the array (or is meant to)
};

// Takes a Title by value, so calling it makes a copy, `title`, with the
// generated copy constructor. That copy holds the same address as the
// caller's object, and `title` is destroyed when print returns.
void print(Title title) { std::cout << title.c_str() << '\n'; }  // copies

// Where it goes wrong, step by step:
//   1. `original` allocates an array holding "Middlemarch".
//   2. print(original) copies the pointer into `title`: two owners.
//   3. print returns; ~Title for `title` deletes the array.
//   4. original.c_str() now points at freed memory: undefined behaviour.
//   5. demo ends; ~Title for `original` deletes the same array again: a
//      double free, also undefined behaviour.
void demo() {
    Title original("Middlemarch");
    print(original);  // the copy's destructor deletes original's array
    std::cout << original.c_str() << '\n';  // reads freed memory
}   // original's destructor deletes the same array again
// [/snippet:double-free]

}  // namespace

int main() { demo(); }
