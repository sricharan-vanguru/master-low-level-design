#pragma once

#include <cstddef>
#include <string>

// [snippet:data]
// What every document has, whatever stage of review it is in.
struct DocumentData {
    std::string title;
    std::string author;
    std::string content;
    int version = 0;  // goes up by one each time the document is published
};

// How many different reviewers must approve before a document is
// published. `inline constexpr` makes it one compile-time constant that
// every file including this header shares.
inline constexpr std::size_t required_approvals = 2;
// [/snippet:data]
