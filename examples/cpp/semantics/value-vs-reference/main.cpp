#include "notice.hpp"
#include "shelf.hpp"

#include <iostream>

using lld::semantics::Notice;
using lld::semantics::OverdueNotice;
using lld::semantics::Shelf;

int main() {
    // [snippet:copies]
    Shelf mine;  // a new, empty Shelf
    mine.add("Persuasion");

    // `=` with a new variable makes a copy: `copy` gets its own vector
    // holding its own "Persuasion" string.
    Shelf copy = mine;      // a second, independent Shelf
    copy.add("Emma");       // changes copy only: mine still has 1 title

    // The `&` makes `alias` a reference, not a new Shelf. No copy is made,
    // and from now on alias and mine are two names for one object.
    Shelf& alias = mine;    // another name for the same Shelf
    alias.add("Ivanhoe");   // so this adds to mine: now 2 titles

    // mine: Persuasion, Ivanhoe. copy: Persuasion, Emma.
    std::cout << "mine: " << mine.size() << ", copy: " << copy.size() << '\n';
    // [/snippet:copies]

    // [snippet:calls]
    // mine holds 2 titles here: Persuasion and Ivanhoe.
    // By value: the function adds "Draft" to its own copy and returns 3;
    // mine is not touched and still has 2.
    std::cout << "by value returns " << lld::semantics::size_after_adding_draft(mine)
              << "; mine still has " << mine.size() << '\n';
    // By reference: the two classics are added to mine itself: 4 titles.
    lld::semantics::add_classics(mine);
    std::cout << "after add_classics, mine has " << mine.size() << '\n';
    // By const reference: reads mine without copying it. Titles with 10 or
    // more characters: Persuasion (10), Middlemarch (11), Bleak House (11,
    // the space counts). Ivanhoe (7) is too short, so the answer is 3.
    std::cout << "long titles: " << lld::semantics::count_long_titles(mine, 10) << '\n';
    // [/snippet:calls]

    // [snippet:slicing]
    // The same OverdueNotice is passed to both functions. describe takes
    // a const Notice&, so it sees the real object and the override runs.
    // describe_copy takes a Notice by value, so it gets a sliced copy and
    // prints the base-class text.
    const OverdueNotice overdue;
    std::cout << "by reference: " << lld::semantics::describe(overdue) << '\n';
    std::cout << "by value:     " << lld::semantics::describe_copy(overdue) << '\n';
    // [/snippet:slicing]
}
