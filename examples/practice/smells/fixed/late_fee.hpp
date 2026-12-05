#pragma once

// PRC-06, snippet 1 reworked: the late fee from types that say what each
// value is, so the kiosk's swapped call no longer compiles.
// Ownership: plain values only. Thread safety: none needed.

#include <algorithm>
#include <compare>
#include <cstdint>

namespace prc_smell_fixed {

// [snippet:fixed]
// Money as a whole number of pence: exact, and not a bare number. Braces
// refuse a double, so Pence{0.25} does not compile.
struct Pence {
    std::int64_t value = 0;
    friend auto operator<=>(const Pence&, const Pence&) = default;
};

// A day, counted from the day the library opened.
struct LibraryDay {
    int value = 0;
    friend auto operator<=>(const LibraryDay&, const LibraryDay&) = default;
};

// The two amounts that always travel together, named at the call site.
struct FeeRule {
    Pence per_day;
    Pence cap;
};

// The loan knows its own due day, so a caller cannot pass it in the wrong
// place: the second argument is a plain day, the first a Loan.
struct Loan {
    LibraryDay due;
};

inline Pence late_fee(const Loan& loan, LibraryDay returned, const FeeRule& rule) {
    if (returned <= loan.due) {
        return Pence{0};  // on time or early: no fee
    }
    const std::int64_t days_late = returned.value - loan.due.value;
    return Pence{std::min(days_late * rule.per_day.value, rule.cap.value)};
}

// The library's one rule. Designated initialisers name each amount.
inline constexpr FeeRule standard_rule{.per_day = Pence{25}, .cap = Pence{500}};

inline Pence fee_at_desk(const Loan& loan, LibraryDay today) {
    return late_fee(loan, today, standard_rule);
}
// [/snippet:fixed]

}  // namespace prc_smell_fixed
