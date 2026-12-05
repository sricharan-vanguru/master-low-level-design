#pragma once

#include <utility>
#include <variant>

namespace tickets {

// [snippet:expected]
// Either a value or the reason there is none: a small stand-in for C++23
// std::expected, which the compilers this site targets do not all have yet.
// A refusal (a seat already held, a hold that expired) is an ordinary
// answer here, not an exception, so callers must look at it: [[nodiscard]]
// makes the compiler warn when a result is ignored.
// T and E must be different types, so that the variant can tell them apart.
template <typename T, typename E>
class [[nodiscard]] Expected {
public:
    // Both constructors are implicit on purpose, so a function can simply
    // `return booking;` or `return ConfirmError::hold_expired;`.
    Expected(T value) : value_(std::move(value)) {}
    Expected(E error) : value_(error) {}

    [[nodiscard]] bool has_value() const { return std::holds_alternative<T>(value_); }
    explicit operator bool() const { return has_value(); }

    // value() throws std::bad_variant_access if this holds an error, and
    // error() throws it if this holds a value. Check has_value() first.
    [[nodiscard]] const T& value() const { return std::get<T>(value_); }
    [[nodiscard]] E error() const { return std::get<E>(value_); }

    friend bool operator==(const Expected&, const Expected&) = default;

private:
    std::variant<T, E> value_;
};
// [/snippet:expected]

}  // namespace tickets
