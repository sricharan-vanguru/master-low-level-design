// Small value types shared by the whole library: dates, money, and the
// three kinds of identifier, each its own type so they cannot be mixed up.
#pragma once

#include <chrono>
#include <compare>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

namespace library {

// [snippet:types]
// A calendar day. Loans and fines count whole days, never hours.
using Date = std::chrono::sys_days;

// Money in whole cents, never floating point.
using Cents = std::int64_t;

struct MemberId {
    std::uint32_t value = 0;
    auto operator<=>(const MemberId&) const = default;
};

// The book as published: one ISBN, however many copies the library owns.
class Isbn {
public:
    // Thirteen digits. The check digit is not verified, a known limitation.
    explicit Isbn(std::string digits) : digits_(std::move(digits)) {
        if (digits_.size() != 13 ||
            digits_.find_first_not_of("0123456789") != std::string::npos) {
            throw std::invalid_argument("an ISBN has 13 digits: " + digits_);
        }
    }
    const std::string& str() const { return digits_; }
    auto operator<=>(const Isbn&) const = default;

private:
    std::string digits_;
};

// One physical copy: the label stuck inside the cover.
class Barcode {
public:
    explicit Barcode(std::string label) : label_(std::move(label)) {
        if (label_.empty()) throw std::invalid_argument("a barcode cannot be empty");
    }
    const std::string& str() const { return label_; }
    auto operator<=>(const Barcode&) const = default;

private:
    std::string label_;
};
// [/snippet:types]

std::string format_date(Date day);
std::string format_cents(Cents cents);

}  // namespace library
