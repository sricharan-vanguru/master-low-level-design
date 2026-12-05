#include "account.hpp"

#include <cassert>
#include <stdexcept>
#include <utility>

namespace lld::invariants {

// [snippet:constructor]
// The members are set first (balance 0, empty history, open, from their
// defaults in the class), which already makes every invariant true. The
// one thing left to check is the limit. Throwing from a constructor means
// no Account object is created at all, so a caller can never hold one with
// a useless limit.
Account::Account(std::string owner, std::int64_t daily_limit_cents)
    : owner_(std::move(owner)), daily_limit_cents_(daily_limit_cents) {
    if (daily_limit_cents_ <= 0) {
        throw std::invalid_argument("Account: daily limit must be positive");
    }
    // assert(condition) stops the program with a message if the condition
    // is false, but only in debug builds: with NDEBUG defined (a release
    // build) the whole line is removed.
    assert(invariants_hold());
}
// [/snippet:constructor]

void Account::check_arguments(int day, std::int64_t amount_cents) const {
    if (amount_cents <= 0) {
        throw std::invalid_argument("Account: amount must be positive");
    }
    if (!history_.empty() && day < history_.back().day) {
        throw std::invalid_argument("Account: day is earlier than the last transaction");
    }
}

std::int64_t Account::withdrawn_on(int day) const {
    std::int64_t total = 0;
    for (const Transaction& t : history_) {
        if (t.day == day && t.amount_cents < 0) {
            total -= t.amount_cents;  // amount is negative: this adds its size
        }
    }
    return total;
}

// [snippet:record]
// The only function that changes the balance or the history, so invariant 1
// is kept in one place.
// amount_cents is already signed here: positive for a deposit, negative for
// a withdrawal. `{day, amount_cents}` builds a Transaction in field order.
void Account::record(int day, std::int64_t amount_cents) {
    history_.push_back({day, amount_cents});  // may throw; then nothing changed
    balance_cents_ += amount_cents;
}
// [/snippet:record]

Outcome Account::deposit(int day, std::int64_t amount_cents) {
    check_arguments(day, amount_cents);
    if (!open_) {
        return Outcome::account_closed;
    }
    record(day, amount_cents);
    assert(invariants_hold());
    return Outcome::done;
}

// [snippet:withdraw]
// Three stages, in this order: reject caller mistakes (throw), check the
// business rules (return a refusal), and only then change anything.
Outcome Account::withdraw(int day, std::int64_t amount_cents) {
    check_arguments(day, amount_cents);  // throws on a bad amount or day
    if (!open_) {
        return Outcome::account_closed;
    }
    if (amount_cents > balance_cents_) {
        return Outcome::insufficient_funds;  // keeps invariant 2
    }
    // What was already taken out today, plus this request, must stay within
    // the limit. Reaching the limit exactly is allowed (`>` not `>=`).
    if (withdrawn_on(day) + amount_cents > daily_limit_cents_) {
        return Outcome::over_daily_limit;  // keeps invariant 4
    }
    record(day, -amount_cents);  // the minus sign makes it a withdrawal
    assert(invariants_hold());
    return Outcome::done;
}

// close has no arguments to check, so it starts at the business rules.
Outcome Account::close() {
    if (!open_) {
        return Outcome::account_closed;
    }
    if (balance_cents_ != 0) {
        return Outcome::still_has_money;  // keeps invariant 5
    }
    open_ = false;
    assert(invariants_hold());
    return Outcome::done;
}
// [/snippet:withdraw]

// [snippet:check]
// Re-checks the invariants from the raw data, trusting nothing that was
// stored for speed. One pass over the history adds up the amounts (for 1),
// compares each entry's day with the one before it (for 3), and checks each
// entry's day against the limit (for 4). Then the last line checks 1, 2,
// and the part of 5 that can be seen: a closed account has a zero balance.
// ("Records nothing more" is about future calls; deposit and withdraw keep
// it by refusing.) Returns false at the first broken rule.
bool Account::invariants_hold() const {
    std::int64_t sum = 0;
    for (std::size_t i = 0; i < history_.size(); ++i) {
        sum += history_[i].amount_cents;
        // `i > 0` first: entry 0 has no entry before it, and `&&` stops
        // before history_[i - 1] would be read.
        if (i > 0 && history_[i].day < history_[i - 1].day) {
            return false;  // 3
        }
        // withdrawn_on scans the whole history again, so this loop does
        // about n * n steps for n transactions: slow, but simple and sure.
        if (withdrawn_on(history_[i].day) > daily_limit_cents_) {
            return false;  // 4
        }
    }
    return sum == balance_cents_      // 1
           && balance_cents_ >= 0     // 2
           && (open_ || balance_cents_ == 0);  // 5: open, or else empty
}
// [/snippet:check]

}  // namespace lld::invariants
