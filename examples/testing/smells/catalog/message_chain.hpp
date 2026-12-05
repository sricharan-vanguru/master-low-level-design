#pragma once

// Message chains: checkout reaching through a customer, an account, and a
// wallet to read a balance; then asking the customer instead.

#include <cstdint>

namespace message_chain {

namespace flawed {
// [snippet:flawed]
// FLAWED (shown as a smell; do not copy). Three plain structs, each holding
// the next by value: a Customer has an Account, which has a Wallet, which
// has a balance. Everything is public, so any code can reach all the way in.
struct Wallet {
    std::int64_t balance_cents = 0;
};
struct Account {
    Wallet wallet;
};
struct Customer {
    Account account;
};

// Checkout knows how a customer's money is stored, three levels down.
// Where it goes wrong: the chain customer.account.wallet.balance_cents
// spells out the whole layout. If an account gets a second wallet or a
// credit limit, this line, and every line like it, has to change.
inline bool can_place_order(const Customer& customer, std::int64_t total_cents) {
    return customer.account.wallet.balance_cents >= total_cents;
}
// [/snippet:flawed]
}  // namespace flawed

namespace fixed {
// [snippet:fixed]
// Each level now keeps its data private and answers a question about it.
// Nobody outside a Wallet can read balance_cents_; they can only ask
// whether it covers an amount.
class Wallet {
public:
    explicit Wallet(std::int64_t balance_cents) : balance_cents_(balance_cents) {}
    bool covers(std::int64_t cents) const { return balance_cents_ >= cents; }

private:
    std::int64_t balance_cents_;
};

// An Account answers "can you pay this?" by asking its wallet. Today
// that is a plain forward; a credit limit would be added here, and only
// here. The constructor copies the Wallet it is given, which is cheap:
// a Wallet is one integer.
class Account {
public:
    explicit Account(Wallet wallet) : wallet_(wallet) {}
    bool can_pay(std::int64_t cents) const { return wallet_.covers(cents); }

private:
    Wallet wallet_;
};

// A Customer answers the same question by asking its account. Checkout
// talks only to the customer it was given.
class Customer {
public:
    explicit Customer(Account account) : account_(account) {}
    bool can_pay(std::int64_t cents) const { return account_.can_pay(cents); }

private:
    Account account_;
};

// Checkout asks the question it has, and no more.
inline bool can_place_order(const Customer& customer, std::int64_t total_cents) {
    return customer.can_pay(total_cents);
}
// [/snippet:fixed]
}  // namespace fixed

}  // namespace message_chain
