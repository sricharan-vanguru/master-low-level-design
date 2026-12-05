#include "line.hpp"

#include <stdexcept>

long long amount_cents(const Line& line) {
    if (line.unit_price_cents < 0) {
        throw std::invalid_argument{"price must not be negative: " + line.item};
    }
    if (line.quantity < 1) {
        throw std::invalid_argument{"quantity must be at least 1: " + line.item};
    }
    return line.unit_price_cents * line.quantity;
}

long long tax_at(long long amount, int basis_points) {
    return (amount * basis_points + 5000) / 10000;
}
