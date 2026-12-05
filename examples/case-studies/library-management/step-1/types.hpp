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
// `using` gives an existing type a shorter name: Date *is*
// std::chrono::sys_days, a count of days since 1 January 1970. Adding
// days{21} to a Date gives the date three weeks later, and subtracting
// two Dates gives the number of days between them.
using Date = std::chrono::sys_days;

// Money in whole cents, never floating point: 0.25 is stored as 25, so
// adding fines is exact. std::int64_t is a 64-bit signed integer, far
// larger than any fine.
using Cents = std::int64_t;

// A member's number, wrapped in its own type. A plain int would let a
// caller pass any number, such as a count of loans, where a member was
// meant; a separate type makes that a compile error. Written MemberId{1}.
struct MemberId {
    std::uint32_t value = 0;
    // `<=>` (the "spaceship" operator) set to `= default` asks the
    // compiler to write ==, !=, <, <=, >, and >= by comparing `value`.
    // == is needed to compare two ids, < to use MemberId as a std::map key.
    auto operator<=>(const MemberId&) const = default;
};

// The book as published: one ISBN, however many copies the library owns.
// A value object: it checks its text once, when it is made, so every Isbn
// that exists is well formed, and two Isbns with the same digits are equal.
class Isbn {
public:
    // Thirteen digits. The check digit is not verified, a known limitation.
    // `explicit` stops a plain std::string turning into an Isbn without the
    // caller writing Isbn(...). The parameter is taken by value and moved
    // into digits_ (std::move hands over the text instead of copying it),
    // so the checks below look at digits_, not at the moved-from parameter.
    // find_first_not_of returns the position of the first character that is
    // not a digit, or std::string::npos ("no position") if every one is.
    // Throws std::invalid_argument for anything else, so no bad Isbn exists.
    explicit Isbn(std::string digits) : digits_(std::move(digits)) {
        if (digits_.size() != 13 ||
            digits_.find_first_not_of("0123456789") != std::string::npos) {
            throw std::invalid_argument("an ISBN has 13 digits: " + digits_);
        }
    }
    const std::string& str() const { return digits_; }
    // Compares by the digits: needed to find a title by ISBN in a std::map.
    auto operator<=>(const Isbn&) const = default;

private:
    std::string digits_;
};

// One physical copy: the label stuck inside the cover.
// The same pattern as Isbn: checked once, compared by its text.
class Barcode {
public:
    // Any label that is not empty. Throws std::invalid_argument for "".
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
