#pragma once

#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace inventory {

// [snippet:refusal]
// Why the inventory said no. Every refusal leaves the inventory exactly as
// it was, so the caller can show the reason and try something else.
enum class Reason {
    unknown_product,
    unknown_warehouse,
    already_exists,        // add_product or add_warehouse with an id in use
    bad_quantity,          // zero or negative
    bad_threshold,         // a negative low-stock threshold
    empty_order,           // reserve with no lines
    not_enough_available,  // available (on hand minus reserved) is too low
    would_overflow,        // receiving this much would overflow the count
    unknown_reservation,
    already_committed,     // release asked of a reservation that has shipped
    already_released,      // commit asked of a reservation that was released
    same_warehouse,        // a transfer from a warehouse to itself
    already_expired,       // receiving stock whose expiry date has passed
    batch_expired,         // commit of stock whose batch expired after reserving
};

[[nodiscard]] inline std::string_view to_string(Reason reason) {
    switch (reason) {
        case Reason::unknown_product: return "unknown product";
        case Reason::unknown_warehouse: return "unknown warehouse";
        case Reason::already_exists: return "already exists";
        case Reason::bad_quantity: return "bad quantity";
        case Reason::bad_threshold: return "bad threshold";
        case Reason::empty_order: return "empty order";
        case Reason::not_enough_available: return "not enough available";
        case Reason::would_overflow: return "would overflow";
        case Reason::unknown_reservation: return "unknown reservation";
        case Reason::already_committed: return "already committed";
        case Reason::already_released: return "already released";
        case Reason::same_warehouse: return "same warehouse";
        case Reason::already_expired: return "already expired";
        case Reason::batch_expired: return "batch expired";
    }
    return "?";  // not reached: every enumerator is handled above
}

// The reason as an enum (for code to branch on) and as text (for people).
struct Refusal {
    Reason reason;
    std::string text;
};

// Either the value an operation produced or the Refusal saying why it did
// not happen. (std::expected does the same job but arrives in C++23; this
// project is C++20.) The constructors are implicit on purpose, so a function
// returning Result<int> can write either `return 5;` or
// `return Refusal{...};`.
template <typename T>
class Result {
public:
    Result(T value) : outcome_(std::move(value)) {}
    Result(Refusal refusal) : outcome_(std::move(refusal)) {}

    [[nodiscard]] bool ok() const { return std::holds_alternative<T>(outcome_); }

    // Throws std::logic_error if this is a refusal: asking for a value that
    // does not exist is a bug in the caller, not a business outcome.
    //
    // Two versions, chosen by whether the Result is a named variable (&) or a
    // temporary (&&), as std::optional does. On a named Result you get a
    // reference. On a temporary, such as `inventory.commit(id).value()`, you
    // get a copy taken out of it, because a reference would dangle as soon as
    // the temporary is destroyed at the end of the statement.
    [[nodiscard]] const T& value() const& {
        check_ok();
        return std::get<T>(outcome_);
    }
    [[nodiscard]] T value() && {
        check_ok();
        return std::get<T>(std::move(outcome_));
    }
    // Throws std::logic_error if the operation succeeded.
    [[nodiscard]] const Refusal& refusal() const& {
        check_refused();
        return std::get<Refusal>(outcome_);
    }
    [[nodiscard]] Refusal refusal() && {
        check_refused();
        return std::get<Refusal>(std::move(outcome_));
    }
    [[nodiscard]] Reason reason() const { return refusal().reason; }

private:
    void check_ok() const {
        if (!ok()) {
            throw std::logic_error("value() of a refusal: " + std::get<Refusal>(outcome_).text);
        }
    }
    void check_refused() const {
        if (ok()) throw std::logic_error("refusal() of a success");
    }

    std::variant<T, Refusal> outcome_;
};
// [/snippet:refusal]

}  // namespace inventory
