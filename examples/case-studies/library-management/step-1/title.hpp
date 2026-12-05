// A title is the book as published. Members borrow copies, but they wait
// for titles: any copy of the book will do.
#pragma once

#include "types.hpp"

#include <optional>
#include <string>

namespace library {

// [snippet:title]
// A plain struct: four public members and no rules of its own to guard.
// Title{isbn, name, author, hold} lists them in this order. A title is
// stored and loaded as a whole, hold included, by TitleRepository.
struct Title {
    Isbn isbn;
    std::string name;
    std::string author;
    // Step 1: at most one member waits for a title. The optional says so
    // in the type; there is no second place to put another member.
    // Empty (std::nullopt) means nobody is waiting; holding a MemberId
    // means that member is waiting for the next free copy.
    std::optional<MemberId> hold;
};
// [/snippet:title]

}  // namespace library
