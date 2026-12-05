#include "reading_list.hpp"

#include <iostream>

int main() {
    lld::orientation::ReadingList list;
    // [snippet:usage]
    // std::boolalpha makes std::cout print a bool as true or false instead
    // of 1 or 0. Each add returns whether the title was added.
    std::cout << std::boolalpha;
    std::cout << "add Design Patterns: " << list.add("Design Patterns") << '\n';
    // A second add of the same title is refused: titles are unique.
    std::cout << "add Design Patterns again: "  << list.add("Design Patterns") << '\n';
    // An empty title is refused too, so the list still holds one title.
    std::cout << "add empty title: "  << list.add("") << '\n';
    std::cout << "size: " << list.size() << '\n';
    // [/snippet:usage]
}
