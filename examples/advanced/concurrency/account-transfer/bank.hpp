#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <mutex>
#include <vector>

namespace bank {

// [snippet:types]
// Accounts are numbered 0, 1, 2, ... in the order they were opened.
using AccountId = std::size_t;

// One transfer: `cents` moved from one account to another. A plain value,
// copied into the ledger and handed to the listener.
struct Transfer {
    AccountId from;
    AccountId to;
    std::int64_t cents;

    // "= default": the compiler writes ==, comparing the members in order.
    friend bool operator==(const Transfer&, const Transfer&) = default;
};

// What statement() returns: a copy, so the caller reads it with no lock.
struct Statement {
    std::int64_t opening_cents = 0;
    std::int64_t balance_cents = 0;
    std::vector<Transfer> entries;  // every transfer into or out of the account
};

// Any callable that takes a Transfer: a function, a lambda, and so on.
// An empty std::function means "no listener".
using TransferListener = std::function<void(const Transfer&)>;
// [/snippet:types]

// [snippet:bank]
// Thread safety: safe. Any number of threads may call any member at the
// same time.
//
// Locking:
// - The accounts are fixed when the Bank is made, so finding one needs no
//   lock. Each account's balance is guarded by that account's mutex.
// - ledger_ is guarded by ledger_mutex_.
// Lock order, which every member follows:
// 1. Account mutexes come before ledger_mutex_, never after it.
// 2. Two account mutexes are taken together, by one std::scoped_lock.
// 3. No lock is held while the listener runs.
// The listener may be called from several threads at once, so it must be
// safe for that. A balance it reads may already have changed again.
class Bank {
public:
    // Opens one account per entry of opening_cents, numbered 0, 1, 2, ...
    // `listener` is optional: the default, {}, is an empty std::function,
    // and then transfer() calls nobody.
    explicit Bank(const std::vector<std::int64_t>& opening_cents, TransferListener listener = {});

    // Moves money between two different accounts. Returns false, and
    // changes nothing, if `from` holds less than `cents`. Throws
    // std::invalid_argument for an unknown account, the same account
    // twice, or an amount that is not above zero. Strong guarantee for the
    // transfer itself; if the listener throws, the exception propagates
    // after the transfer has been made and recorded.
    bool transfer(AccountId from, AccountId to, std::int64_t cents);

    // Locks only that account's mutex. Throws std::invalid_argument for an
    // unknown account.
    [[nodiscard]] std::int64_t balance(AccountId id) const;

    // The balance and the transfers that produced it, at one moment.
    // Locks the account, then the ledger (rule 1). Throws
    // std::invalid_argument for an unknown account.
    [[nodiscard]] Statement statement(AccountId id) const;

    // How many transfers have been made. Locks only ledger_mutex_.
    [[nodiscard]] std::size_t transfer_count() const;
    [[nodiscard]] std::size_t account_count() const noexcept { return accounts_.size(); }

private:
    // One account and the mutex that guards its balance.
    struct Account {
        explicit Account(std::int64_t opening) : opening_cents(opening), balance_cents(opening) {}

        const std::int64_t opening_cents;  // never changes, so needs no lock
        mutable std::mutex mutex;  // mutable: const members such as balance() lock it
        std::int64_t balance_cents;  // guarded by mutex
    };

    // Returns the account with that number, or throws
    // std::invalid_argument. No lock: the set of accounts never changes.
    // Two versions, so that const members get a const Account.
    Account& find(AccountId id);
    const Account& find(AccountId id) const;

    // A std::mutex cannot be moved, so Account cannot either. A deque
    // builds each element in place and never moves it.
    std::deque<Account> accounts_;
    mutable std::mutex ledger_mutex_;
    std::vector<Transfer> ledger_;  // guarded by ledger_mutex_
    // Set once by the constructor and never changed, so reading it from
    // many threads needs no lock.
    const TransferListener listener_;
};
// [/snippet:bank]

}  // namespace bank
