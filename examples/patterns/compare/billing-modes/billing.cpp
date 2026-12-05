#include "billing.hpp"

#include <stdexcept>

namespace billing {

Cents with_tax(Cents net) {
    if (net < 0) {
        throw std::invalid_argument{"an amount cannot be negative"};
    }
    return (net * (100 + tax_percent) + 50) / 100;
}

std::string money(Cents amount) {
    if (amount < 0) {
        throw std::invalid_argument{"an amount cannot be negative"};
    }
    const Cents cents = amount % 100;
    return std::to_string(amount / 100) + (cents < 10 ? ".0" : ".") + std::to_string(cents);
}

void require_usage(int gigabytes) {
    if (gigabytes < 0) {
        throw std::invalid_argument{"usage cannot be negative"};
    }
}

}  // namespace billing
