#include "cart.hpp"

#include <string>

std::string money(int cents) {
    const std::string sign = cents < 0 ? "-" : "";
    const int amount = cents < 0 ? -cents : cents;
    const int rest = amount % 100;
    return sign + std::to_string(amount / 100) + (rest < 10 ? ".0" : ".") + std::to_string(rest);
}
