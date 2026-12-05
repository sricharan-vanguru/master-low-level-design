#include "payments.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>

namespace {
const char* code_of(Currency currency) {
    switch (currency) {
    case Currency::eur:
        return "EUR";
    case Currency::usd:
        return "USD";
    case Currency::gbp:
        return "GBP";
    }
    throw std::invalid_argument{"unknown currency"};
}
}  // namespace

std::string display_amount(std::int64_t cents, Currency currency) {
    if (cents < 0) {
        throw std::invalid_argument{"display_amount needs an amount of zero or more"};
    }
    const char* code = code_of(currency);
    const std::int64_t whole = cents / 100;
    const std::int64_t part = cents % 100;
    return std::to_string(whole) + (part < 10 ? ".0" : ".") + std::to_string(part) + " " + code;
}
