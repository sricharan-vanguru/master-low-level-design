#pragma once

// [snippet:vendor]
// Imagine this header came with an SMS provider's library: a plain
// function, not an interface, and not ours to change. Returns 0 if the
// message was accepted, 1 if the number is invalid, 2 if the network is
// busy; other values are reserved.
// Only a declaration: it says the function exists, not what it does. Which definition the
// program gets is decided when it is linked, which is the link seam on this page.
// It takes C-style strings (pointers to characters ending in a zero byte), not std::string.
namespace vendor {
int sms_send(const char* number, const char* text);
}
// [/snippet:vendor]
