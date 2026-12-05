// CPP-02 example: a constructor that establishes an invariant.
//
// Ownership: a plain value. Thread safety: immutable after construction, so
// safe to read from several threads.
#pragma once

#include <stdexcept>

namespace lld::lifetime {

// [snippet:loan-period]
// How long one loan lasts, in days. Build it from an int; read it back
// with days(). Throws std::out_of_range for anything outside 1 to 90.
// Invariant: 1 <= days() <= 90. There is no way to change the value, so the
// constructor is the only place the rule needs checking.
class LoanPeriod {
public:
    // `explicit`: an int is not silently turned into a LoanPeriod.
    // `: days_(checked(days))` is the member initializer list: it gives
    // days_ its value before the (empty) body `{}` runs. The value it uses
    // is whatever checked(days) returns, and checked throws for a bad
    // value, so days_ is never set to a bad number, not even for a moment.
    explicit LoanPeriod(int days) : days_(checked(days)) {}

    [[nodiscard]] int days() const noexcept { return days_; }

private:
    // A private helper: returns `days` unchanged if it is in range, and
    // throws otherwise. `static` means it belongs to the class, not to one
    // object, so it cannot read days_ by mistake (days_ has no value yet
    // when the initializer list calls it); it needs only its argument.
    // `days < 1 || days > 90` is true when the value is below the range OR
    // above it; 1 and 90 themselves are accepted.
    static int checked(int days) {
        if (days < 1 || days > 90) throw std::out_of_range("loan period must be 1 to 90 days");
        return days;
    }

    int days_;  // no "= ..." default: the constructor always sets it
};
// [/snippet:loan-period]

}  // namespace lld::lifetime
