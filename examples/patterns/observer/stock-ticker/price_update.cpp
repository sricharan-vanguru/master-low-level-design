#include "price_update.hpp"

#include <string>

std::string money(int cents) {
    const int rest = cents % 100;
    return std::to_string(cents / 100) + (rest < 10 ? ".0" : ".") + std::to_string(rest);
}
