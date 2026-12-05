// A stand-in for the vendor's real library, so the demo can run without
// one: it prints each message instead of sending it. It refuses numbers
// that are not a "+" followed by digits, as the real service would.

#include "vendor_sms.hpp"

#include <cctype>
#include <cstring>
#include <iostream>

namespace vendor {

int sms_send(const char* number, const char* text) {
    const std::size_t length = std::strlen(number);
    bool valid = length > 1 && number[0] == '+';
    for (std::size_t i = 1; valid && i < length; ++i) {
        valid = std::isdigit(static_cast<unsigned char>(number[i])) != 0;
    }
    if (!valid) return 1;
    std::cout << "  [sms to " << number << "] " << text << '\n';
    return 0;
}

}  // namespace vendor
