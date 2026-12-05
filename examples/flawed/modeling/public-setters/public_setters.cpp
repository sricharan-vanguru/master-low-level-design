// FLAWED EXAMPLE (MOD-06): an account whose every field has a public
// setter, so each caller must remember the rules, and one that forgets breaks
// them. Compiled to show that it builds without warnings; never run as a
// test. Corrected in modeling/invariants/bank-free-account.
//
// Ownership: Account owns its history by value. Thread safety: none.
#include <cstdint>
#include <vector>

// [snippet:flawed]
// The fields are private, but every one can be changed from outside, with
// no checks. The class itself keeps no rule: no "balance >= 0", no
// "balance == sum of history", no "closed means empty".
class Account {
public:
    [[nodiscard]] std::int64_t balance_cents() const { return balance_cents_; }
    // FLAW: accepts any number, including a negative one, and does not
    // touch the history, so balance and history can disagree.
    void set_balance_cents(std::int64_t cents) { balance_cents_ = cents; }

    [[nodiscard]] bool is_open() const { return open_; }
    // FLAW: closes (or reopens) whatever the balance is.
    void set_open(bool open) { open_ = open; }

    // FLAW: returns a non-const reference (no const anywhere), so a caller
    // can add, change, or erase history entries directly.
    [[nodiscard]] std::vector<std::int64_t>& history() { return history_; }

private:
    std::int64_t balance_cents_ = 0;
    bool open_ = true;
    std::vector<std::int64_t> history_;
};

// Written carefully: checks the rules, and updates both balance and history.
// It works, but only because this author remembered every rule. A refused
// withdrawal does nothing and says nothing: the caller cannot tell why.
void withdraw(Account& account, std::int64_t cents) {
    if (account.is_open() && cents > 0 && cents <= account.balance_cents()) {
        account.set_balance_cents(account.balance_cents() - cents);
        account.history().push_back(-cents);
    }
}

// Written later, elsewhere, by someone in a hurry.
// GOES WRONG: takes 500 cents with no balance check (overdraft allowed) and
// no history entry (the history's sum no longer matches the balance).
void charge_card_fee(Account& account) {
    account.set_balance_cents(account.balance_cents() - 500);
}

// GOES WRONG: closes without checking that the balance is zero.
void close(Account& account) {
    account.set_open(false);
}

int main() {
    Account account;
    account.set_balance_cents(300);  // a deposit, with no history entry
    withdraw(account, 200);    // balance 100; history {-200}, which sums to -200
    charge_card_fee(account);  // balance -400: an overdraft
    close(account);            // closed while it owes money
    // Exit code 1 means "the balance went negative". The compiler accepted
    // every line: nothing in the class could stop these mistakes.
    return account.balance_cents() < 0 ? 1 : 0;
}
// [/snippet:flawed]
