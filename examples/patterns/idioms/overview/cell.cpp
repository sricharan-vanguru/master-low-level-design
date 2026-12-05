#include "cell.hpp"

std::string to_text(Money money) {
    const long long cents = money.cents;  // so that negating INT_MIN cannot overflow
    const long long size = cents < 0 ? -cents : cents;
    const long long fraction = size % 100;
    return (cents < 0 ? "-" : "") + std::to_string(size / 100) + (fraction < 10 ? ".0" : ".") +
           std::to_string(fraction);
}

std::string to_text(Percent percent) {
    return (percent.value > 0 ? "+" : "") + std::to_string(percent.value) + "%";
}

std::string to_text(const Label& label) { return label.text; }
