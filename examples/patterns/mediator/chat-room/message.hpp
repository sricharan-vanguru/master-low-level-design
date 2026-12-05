#pragma once

#include <string>

// [snippet:message]
// One message, as a plain value: copied or moved like an int, with no
// pointers to anyone. The room reads `from` and `to` to decide who gets it.
// Brace lists such as {"ana", "", "hi"} fill the fields in this order.
struct Message {
    std::string from;  // empty for the room's own notices ("ana joined")
    std::string to;    // empty for everyone; a name for a direct message
    std::string text;
};
// [/snippet:message]
