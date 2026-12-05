#include "money.hpp"

#include <cstdlib>
#include <limits>

namespace pay {

std::string_view code(Currency currency) noexcept {
    switch (currency) {
        case Currency::eur:
            return "EUR";
        case Currency::usd:
            return "USD";
        case Currency::jpy:
            return "JPY";
    }
    return "???";
}

int minor_digits(Currency currency) noexcept {
    switch (currency) {
        case Currency::eur:
        case Currency::usd:
            return 2;
        case Currency::jpy:
            return 0;
    }
    return 0;
}

CurrencyMismatch::CurrencyMismatch(Currency left, Currency right)
    : std::invalid_argument("currency mismatch: " + std::string(code(left)) + " and " +
                            std::string(code(right))) {}

namespace {

using Limits = std::numeric_limits<std::int64_t>;

void require_same(Money left, Money right) {
    if (left.currency() != right.currency()) {
        throw CurrencyMismatch(left.currency(), right.currency());
    }
}

std::int64_t checked_add(std::int64_t a, std::int64_t b) {
    if ((b > 0 && a > Limits::max() - b) || (b < 0 && a < Limits::min() - b)) {
        throw std::overflow_error("amount out of range");
    }
    return a + b;
}

std::int64_t checked_subtract(std::int64_t a, std::int64_t b) {
    if ((b < 0 && a > Limits::max() + b) || (b > 0 && a < Limits::min() + b)) {
        throw std::overflow_error("amount out of range");
    }
    return a - b;
}

std::int64_t checked_multiply(std::int64_t a, std::int64_t b) {
    if (a == 0 || b == 0) {
        return 0;
    }
    // Test whether a * b would leave [min, max] using divisions, none of
    // which can overflow: each divides max or min by a positive number or
    // max by a negative one.
    const bool same_sign = (a > 0) == (b > 0);
    const bool overflow = same_sign ? (a > 0 ? a > Limits::max() / b : a < Limits::max() / b)
                                    : (a > 0 ? b < Limits::min() / a : a < Limits::min() / b);
    if (overflow) {
        throw std::overflow_error("amount out of range");
    }
    return a * b;
}

}  // namespace

Money operator+(Money left, Money right) {
    require_same(left, right);
    return Money::from_minor(checked_add(left.minor_units(), right.minor_units()), left.currency());
}

Money operator-(Money left, Money right) {
    require_same(left, right);
    return Money::from_minor(checked_subtract(left.minor_units(), right.minor_units()), left.currency());
}

Money operator*(Money amount, std::int64_t times) {
    return Money::from_minor(checked_multiply(amount.minor_units(), times), amount.currency());
}

Money operator*(std::int64_t times, Money amount) { return amount * times; }

std::strong_ordering operator<=>(Money left, Money right) {
    require_same(left, right);
    return left.minor_units() <=> right.minor_units();
}

std::string to_string(Money amount) {
    const std::int64_t units = amount.minor_units();
    // The magnitude as unsigned, so that the most negative value works too.
    const std::uint64_t magnitude = units < 0 ? 0 - static_cast<std::uint64_t>(units)
                                              : static_cast<std::uint64_t>(units);
    std::string digits = std::to_string(magnitude);
    const auto minor = static_cast<std::size_t>(minor_digits(amount.currency()));
    if (minor > 0) {
        if (digits.size() <= minor) {
            digits.insert(0, minor + 1 - digits.size(), '0');
        }
        digits.insert(digits.size() - minor, ".");
    }
    return std::string(code(amount.currency())) + " " + (units < 0 ? "-" : "") + digits;
}

// [snippet:allocate-impl]
// The idea: give every part the same base amount, then hand out the units
// that division left over, one each, to the first parts. Example: 1000
// cents in 3 parts is a base of 333 with 1 left over, so 334, 333, 333.
std::vector<Money> allocate(Money amount, int parts) {
    if (parts < 1) {  // checked first: 0 would divide by zero below
        throw std::invalid_argument("allocate: parts must be at least 1");
    }
    const std::int64_t units = amount.minor_units();
    // parts (an int) is converted to std::int64_t for these two lines.
    const std::int64_t base = units / parts;  // rounds toward zero
    // base * parts + left_over == units always holds, and left_over is
    // smaller in size than parts: 1000 % 3 is 1, and -1000 % 3 is -1.
    const std::int64_t left_over = units % parts;  // same sign as units
    // The extra unit is +1 for a positive amount and -1 for a negative one,
    // so each extra moves its part away from zero, as the remainder did.
    const std::int64_t step = left_over < 0 ? -1 : 1;

    std::vector<Money> result;
    result.reserve(static_cast<std::size_t>(parts));  // one allocation; parts >= 1
    for (int i = 0; i < parts; ++i) {
        // std::abs(left_over) is how many parts get an extra unit: the
        // first ones, i = 0, 1, ..., up to that count minus one.
        const bool takes_one_more = i < std::abs(left_over);
        result.push_back(Money::from_minor(base + (takes_one_more ? step : 0), amount.currency()));
    }
    return result;  // the parts add up to units exactly, in amount's currency
}
// [/snippet:allocate-impl]

}  // namespace pay
