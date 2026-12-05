#pragma once

#include <cstddef>
#include <map>
#include <string>

#include "bank.hpp"

namespace atm {

// [snippet:fake-bank]
// A stand-in for the bank's side, for the demo and the tests. It keeps
// accounts, counts wrong PINs, and keeps holds by transaction id, as the
// Bank contract says. It can be told to fail its next call of one kind,
// either before doing anything or after (the reply is lost).
// Names one kind of request, so a test can say which one to fail.
enum class BankCall { verify, available, hold, commit, release };

class FakeBank final : public Bank {
public:
    // The third wrong PIN with no right one in between keeps the card.
    static constexpr int max_tries = 3;

    // pin_key must be the key the PIN pad (toy::seal) used, or no PIN matches.
    explicit FakeBank(unsigned pin_key) : pin_key_(pin_key) {}

    // Test set-up. open_account throws std::invalid_argument for a card
    // that already has an account. block marks a card as blocked, so the
    // next verify keeps it; .at() throws std::out_of_range for an unknown card.
    void open_account(const std::string& card, std::string pin, Money balance);
    void block(const std::string& card) { accounts_.at(card).blocked = true; }

    // The next call of this kind returns unavailable. With applied, it
    // does its work first, so only the reply is lost.
    // `failures_[call] = applied` adds the switch, or replaces one already
    // set for that kind. The next call of that kind removes it, so each
    // switch fails exactly one call.
    void fail_next(BankCall call, bool applied = false) { failures_[call] = applied; }

    // For checks in tests: the account's balance, the total still on hold
    // for the card, and how many sessions are open.
    [[nodiscard]] Money balance(const std::string& card) const { return accounts_.at(card).balance; }
    [[nodiscard]] Money held(const std::string& card) const;
    [[nodiscard]] std::size_t open_sessions() const noexcept { return sessions_.size(); }

    [[nodiscard]] PinReply verify(const std::string& card, const PinBlock& pin) override;
    [[nodiscard]] BalanceReply available(const std::string& session) override;
    [[nodiscard]] BankStatus hold(const std::string& session, const TxnId& id, Money amount) override;
    [[nodiscard]] BankStatus commit(const TxnId& id) override;
    [[nodiscard]] BankStatus release(const TxnId& id) override;
    // Erasing a session that is not there does nothing, so this is safe to
    // repeat, and it cannot throw.
    void end(const std::string& session) noexcept override { sessions_.erase(session); }

private:
    // One customer's account: their PIN (kept here, at the "bank", never in
    // the Atm), money, and the count of wrong PINs in a row.
    struct Account {
        std::string pin;
        Money balance;
        int wrong = 0;
        bool blocked = false;
    };
    // A hold starts held and ends committed (the money is taken) or
    // released (it is given back), and never moves on from either. A
    // release for an id never seen makes one that is released from the start.
    enum class HoldState { held, committed, released };
    struct Hold {
        std::string card;  // empty for a release of an id never held
        Money amount;
        HoldState state = HoldState::held;
    };

    // True if this call must fail; then applied says whether to do it first.
    bool failing(BankCall call, bool& applied);

    // Each std::map is a sorted table from a key to a value. Keeping holds_
    // by TxnId is what makes a repeat recognisable: the same id finds the
    // same hold, so it is not reserved twice.
    unsigned pin_key_;
    std::map<std::string, Account> accounts_;  // card -> account
    std::map<std::string, std::string> sessions_;  // session -> card
    std::map<TxnId, Hold> holds_;
    std::map<BankCall, bool> failures_;  // the fail_next switches still waiting
    int next_session_ = 1;               // sessions are named "s-1", "s-2", ...
};
// [/snippet:fake-bank]

}  // namespace atm
