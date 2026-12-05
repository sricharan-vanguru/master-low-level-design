#include "bank.hpp"

#include <stdexcept>
#include <string>

namespace bank {

Bank::Bank(const std::vector<std::int64_t>& opening_cents, TransferListener listener)
    : listener_(std::move(listener)) {
    for (const std::int64_t opening : opening_cents) {
        accounts_.emplace_back(opening);
    }
}

Bank::Account& Bank::find(AccountId id) {
    if (id >= accounts_.size()) {
        throw std::invalid_argument("no account " + std::to_string(id));
    }
    return accounts_[id];
}

const Bank::Account& Bank::find(AccountId id) const {
    if (id >= accounts_.size()) {
        throw std::invalid_argument("no account " + std::to_string(id));
    }
    return accounts_[id];
}

// [snippet:transfer]
// Moves `cents` from one account to another and records it in the ledger,
// as one step: no other thread sees the money gone from one account but
// not yet in the other. Returns false if the source holds too little.
// The idea, in order: refuse bad requests before any lock; lock both
// accounts together; check; record; move; unlock; only then tell the
// listener.
bool Bank::transfer(AccountId from, AccountId to, std::int64_t cents) {
    // The checks come before any lock, so a bad request never blocks.
    if (from == to) {
        // Locking one std::mutex twice in one thread is undefined behavior.
        throw std::invalid_argument("cannot transfer from an account to itself");
    }
    if (cents <= 0) {
        throw std::invalid_argument("amount must be above zero");
    }
    // find() throws std::invalid_argument for an unknown account. It needs
    // no lock, and the references stay valid: accounts are never added,
    // removed, or moved after the Bank is made.
    Account& source = find(from);
    Account& target = find(to);
    // Built before the locks, so the listener can be given this copy after
    // they are released, without reading any guarded data.
    const Transfer done{from, to, cents};
    {  // the account locks' scope
        // Rule 2: both accounts at once. scoped_lock locks them with a
        // deadlock-avoidance algorithm, whatever order they are named in.
        const std::scoped_lock accounts(source.mutex, target.mutex);
        // Both balances are now this thread's alone until the closing brace below.
        if (source.balance_cents < cents) {
            return false;  // too little money: unlocks both, nothing changed
        }
        {
            // Rule 1: the ledger after the accounts. push_back can throw,
            // so it comes before the balances change.
            const std::scoped_lock ledger(ledger_mutex_);
            ledger_.push_back(done);
        }  // ledger_mutex_ released here; the account mutexes are still held
        // Plain arithmetic, which cannot throw, so once the ledger has the
        // entry the transfer always completes.
        source.balance_cents -= cents;
        target.balance_cents += cents;
    }  // both account mutexes released here
    // Rule 3: every lock is released before code we do not control runs.
    // A std::function converts to false when it is empty (no listener).
    // If the listener throws, the exception leaves transfer(), but the
    // money has already moved and been recorded.
    if (listener_) {
        listener_(done);
    }
    return true;
}
// [/snippet:transfer]

std::int64_t Bank::balance(AccountId id) const {
    const Account& account = find(id);
    const std::scoped_lock lock(account.mutex);
    return account.balance_cents;
}

// [snippet:statement]
// Returns one account's opening balance, current balance, and every ledger
// entry into or out of it, all from the same moment. Throws
// std::invalid_argument for an unknown account.
Statement Bank::statement(AccountId id) const {
    const Account& account = find(id);
    // Rule 1: the account, then the ledger. While this account is locked,
    // no transfer into or out of it can run, so the balance and the
    // entries agree.
    const std::scoped_lock account_lock(account.mutex);
    const std::scoped_lock ledger_lock(ledger_mutex_);
    // {} starts the entries empty; the loop fills them in.
    Statement result{account.opening_cents, account.balance_cents, {}};
    // Scans the whole ledger, every account's transfers, keeping the ones
    // that touch this account. Both locks are held for the whole scan.
    for (const Transfer& entry : ledger_) {
        if (entry.from == id || entry.to == id) {
            result.entries.push_back(entry);  // a copy of the entry
        }
    }
    return result;  // both locks are released after the result is built
}
// [/snippet:statement]

std::size_t Bank::transfer_count() const {
    const std::scoped_lock lock(ledger_mutex_);
    return ledger_.size();
}

}  // namespace bank
