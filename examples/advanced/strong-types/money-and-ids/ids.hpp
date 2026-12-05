// ADV-03 example: one class template for every kind of id.
//
// Ownership: a small value; copy it freely. Thread safety: immutable, so
// safe to share between threads.
#pragma once

#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>

namespace pay {

// [snippet:id]
// A number that names one thing of one kind. Tag is a type that is only
// declared, never defined or created; it exists only so that
// Id<CustomerTag> and Id<InvoiceTag> are different types.
// `template <typename Tag>` makes this a pattern for classes, not one class:
// the compiler writes a separate Id class for each Tag it is used with.
// The body never mentions Tag; its only job is to keep those classes apart.
template <typename Tag>
class Id {
public:
    // `explicit`: a plain number becomes an Id only when the code says so,
    // as in CustomerId{42}. There is no default constructor (no Id()), so
    // every Id holds a number someone chose. constexpr lets an Id be made
    // at compile time, and noexcept says making one never throws.
    constexpr explicit Id(std::uint64_t value) noexcept : value_(value) {}

    // The number itself, for printing or storing. Reading it is explicit,
    // so an Id never turns back into a number by accident either.
    [[nodiscard]] constexpr std::uint64_t value() const noexcept { return value_; }

    // `<=>` (the "spaceship" operator), defaulted, compares the numbers, and
    // from it the compiler also provides ==, !=, <, <=, > and >=. Both
    // parameters are the same Id type, so an InvoiceId cannot be compared
    // with a CustomerId. No other operator is declared, so ids cannot be
    // added or multiplied. `friend` lets it be written inside the class.
    friend constexpr auto operator<=>(Id, Id) noexcept = default;

private:
    std::uint64_t value_;
};

// `struct CustomerTag` here both declares a new struct (in pay, never defined) and
// uses it as the tag, in one go. `using` gives the result a short name.
using CustomerId = Id<struct CustomerTag>;
using InvoiceId = Id<struct InvoiceTag>;
// [/snippet:id]

}  // namespace pay

// [snippet:id-hash]
// One specialization makes every Id usable as an unordered_map key.
// std::unordered_map finds a key's bucket by calling std::hash<Key>. This
// tells the library what std::hash means for an Id of any Tag (a
// "partial specialization": one rule for a whole family of types).
template <typename Tag>
struct std::hash<pay::Id<Tag>> {
    // Hashes an Id by hashing the number inside it. std::hash<std::uint64_t>{}
    // makes a standard hasher for the number, and (...) calls it at once.
    std::size_t operator()(pay::Id<Tag> id) const noexcept {
        return std::hash<std::uint64_t>{}(id.value());
    }
};
// [/snippet:id-hash]
