// MOD-06 example: a basic bank account (no overdraft, no fees) whose
// invariants are stated once and protected by every member function.
//
// Ownership: Account owns its history by value. Thread safety: none; callers
// must not use one Account from two threads at once.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace lld::invariants {

// [snippet:account]
// One entry in the account's history. Money is counted in whole cents in a
// 64-bit integer (std::int64_t), never in a double, so sums are exact:
// $300.00 is 30'000 (the ' only makes long numbers easier to read).
struct Transaction {
    int day;                   // day number since the account opened
    std::int64_t amount_cents;  // positive: deposit; negative: withdrawal
};

// How a request ended: done, or refused for one named reason. Refusals are
// a normal part of using an account, so they are returned, not thrown.
enum class Outcome { done, account_closed, insufficient_funds, over_daily_limit, still_has_money };

// Invariants, true after every public function returns:
// 1. balance_cents() == the sum of every amount in history();
// 2. balance_cents() >= 0 (no overdraft);
// 3. history() is in day order;
// 4. on any one day, withdrawals total at most daily_limit_cents();
// 5. a closed account has a zero balance and records nothing more.
class Account {
public:
    // Throws std::invalid_argument if daily_limit_cents <= 0.
    // A new account is open, with a zero balance and an empty history.
    Account(std::string owner, std::int64_t daily_limit_cents);

    [[nodiscard]] const std::string& owner() const noexcept { return owner_; }
    [[nodiscard]] std::int64_t balance_cents() const noexcept { return balance_cents_; }
    [[nodiscard]] std::int64_t daily_limit_cents() const noexcept { return daily_limit_cents_; }
    [[nodiscard]] bool is_open() const noexcept { return open_; }
    // A const reference: callers can read the history without copying it,
    // but cannot change it.
    [[nodiscard]] const std::vector<Transaction>& history() const noexcept { return history_; }

    // Both throw std::invalid_argument if amount_cents <= 0, or if day is
    // earlier than the last recorded day. Refusals change nothing.
    // amount_cents is always positive: withdraw records it as a negative
    // amount itself. The arguments are checked before anything else, so a
    // bad argument throws even when the account is closed.
    [[nodiscard]] Outcome deposit(int day, std::int64_t amount_cents);
    [[nodiscard]] Outcome withdraw(int day, std::int64_t amount_cents);

    // Refused while money remains: the owner must withdraw it first.
    // Closing a closed account returns account_closed.
    [[nodiscard]] Outcome close();

    // Checks every invariant from scratch. Used by tests and by assert().
    [[nodiscard]] bool invariants_hold() const;

private:
    // Private helpers, used only by the public functions above:
    // throws std::invalid_argument for a bad amount or an out-of-order day;
    void check_arguments(int day, std::int64_t amount_cents) const;
    // the total withdrawn on `day`, as a positive number of cents;
    [[nodiscard]] std::int64_t withdrawn_on(int day) const;
    // appends one transaction and updates the balance to match.
    void record(int day, std::int64_t amount_cents);

    std::string owner_;
    std::int64_t daily_limit_cents_;
    std::int64_t balance_cents_ = 0;  // stored for speed; must match history_
    std::vector<Transaction> history_;  // oldest first
    bool open_ = true;
};
// [/snippet:account]

}  // namespace lld::invariants
