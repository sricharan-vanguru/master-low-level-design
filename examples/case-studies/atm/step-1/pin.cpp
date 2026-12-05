#include "pin.hpp"

#include <cstddef>
#include <stdexcept>

namespace atm::toy {

namespace {
constexpr std::string_view hex = "0123456789abcdef";
}

PinBlock seal(std::string_view digits, unsigned key) {
    if (digits.size() < 4 || digits.size() > 6) throw std::invalid_argument("a PIN has 4 to 6 digits");
    std::string sealed;
    for (std::size_t i = 0; i < digits.size(); ++i) {
        if (digits[i] < '0' || digits[i] > '9') throw std::invalid_argument("a PIN has only digits");
        const unsigned byte = (static_cast<unsigned>(digits[i]) + key + 7U * static_cast<unsigned>(i)) % 256U;
        sealed += hex[byte / 16];
        sealed += hex[byte % 16];
    }
    return PinBlock(std::move(sealed));
}

std::string unseal(const PinBlock& pin, unsigned key) {
    const std::string& sealed = pin.sealed();
    std::string digits;
    for (std::size_t i = 0; i + 1 < sealed.size(); i += 2) {
        const unsigned byte = static_cast<unsigned>(hex.find(sealed[i]) * 16 + hex.find(sealed[i + 1]));
        const unsigned position = static_cast<unsigned>(i / 2);
        digits += static_cast<char>((byte + 256U * 8U - key % 256U - (7U * position) % 256U) % 256U);
    }
    return digits;
}

}  // namespace atm::toy
