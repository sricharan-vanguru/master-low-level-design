#pragma once

#include <concepts>
#include <string>

#include "document.hpp"

// [snippet:edit-lines]
// Calls edit on every line, in order. The edit is a template parameter, as
// in std::for_each: it is used only during this call and never stored, so
// there is no base class, no virtual call, and nothing to erase.
// `template <std::invocable<std::string&> Edit>` means: Edit is whatever
// type the caller passes (the compiler works it out), and it must be
// callable with a std::string&. std::invocable is a C++20 concept; a call
// with something else fails to compile, with a message naming it.
// The compiler writes a separate copy of this function for each Edit type
// it is used with. For a lambda, edit(line) is then a direct call that can
// be inlined; a plain function, such as trim_trailing, arrives as a
// function pointer.
template <std::invocable<std::string&> Edit>
void edit_lines(Document& document, Edit edit) {
    // `std::string&` (not const) is a reference to the line inside the
    // document, so the edit changes the line in place.
    for (std::string& line : document.lines) {
        edit(line);
    }
}
// [/snippet:edit-lines]
