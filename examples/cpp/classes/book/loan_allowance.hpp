// CPP-01 exercise answer: the loan counter of a member, hidden behind an
// interface that keeps its rule true.
//
// Ownership: plain values only. Thread safety: none.
#pragma once

#include <stdexcept>

namespace lld::classes {

// [snippet:loan-allowance]
// How many loans one member may hold, and how many they hold now. Callers
// ask for an operation (record a loan, record a return); the class
// decides whether it is allowed, so the counts can never go wrong.
// Invariant: 0 <= held_ <= limit_.
class LoanAllowance {
public:
    // `explicit` stops an int from silently converting to a LoanAllowance
    // (see the constructors lesson). Throws if the limit is negative.
    // `: limit_(limit)` stores the limit before the body runs; held_ starts
    // at 0 from its default below. A limit of 0 is allowed (a member who
    // may not borrow at all), so only negatives are refused.
    explicit LoanAllowance(int limit) : limit_(limit) {
        if (limit_ < 0) throw std::invalid_argument("loan limit must not be negative");
    }

    [[nodiscard]] int limit() const noexcept { return limit_; }
    [[nodiscard]] int held() const noexcept { return held_; }
    [[nodiscard]] bool can_borrow() const noexcept { return held_ < limit_; }

    // Returns false, and changes nothing, if the member is at the limit.
    // It reuses can_borrow, so the rule "held_ < limit_" is written once.
    bool record_loan() {
        if (!can_borrow()) return false;
        ++held_;
        return true;
    }
    // Returns false, and changes nothing, if the member holds no loans.
    bool record_return() {
        if (held_ == 0) return false;
        --held_;
        return true;
    }

private:
    int limit_;
    int held_ = 0;
};
// [/snippet:loan-allowance]

}  // namespace lld::classes
