#pragma once

#include <chrono>
#include <cstddef>
#include <map>
#include <string>

#include "bank.hpp"
#include "clock.hpp"


namespace atm {

// [snippet:fake-bank]
// A stand-in for the bank's side, for the demo and the tests. It keeps
// accounts, counts wrong PINs, and keeps holds by transaction id, as the
// Bank contract says. It can be told to fail its next call of one kind,
// either before doing anything or after (the reply is lost). A day is a
// calendar day in UTC, read from the clock.
// Names one kind of request, so a test can say which one to fail.
enum class BankCall { verify, available, hold, expect, commit, release };

class FakeBank final : public Bank {
public:
    // The third wrong PIN with no right one in between keeps the card.
    static constexpr int max_tries = 3;

    // clock is not owned and must outlive the bank. It is the bank's own
    // clock: the bank, not the ATM, decides when a day starts. pin_key must
    // be the key the PIN pad (toy::seal) used, or no PIN matches.
    FakeBank(unsigned pin_key, const Clock& clock) : pin_key_(pin_key), clock_(&clock) {}

    // Test set-up. open_account throws std::invalid_argument for a card
    // that already has an account; the daily limit is 500.00 unless given.
    // block marks a card as blocked, so the next verify keeps it.
    void open_account(const std::string& card, std::string pin, Money balance, Money daily_limit = dollars(500));
    void block(const std::string& card) { accounts_.at(card).blocked = true; }

    // The next call of this kind returns unavailable. With applied, it
    // does its work first, so only the reply is lost.
    // Each switch fails exactly one call: the next call of that kind uses
    // it up. Setting it again for the same kind replaces it.
    void fail_next(BankCall call, bool applied = false) { failures_[call] = applied; }

    // For checks in tests. held is the withdrawals still on hold, and
    // expected the deposits announced but not yet credited or released.
    [[nodiscard]] Money balance(const std::string& card) const { return accounts_.at(card).balance; }
    [[nodiscard]] Money held(const std::string& card) const;
    [[nodiscard]] Money expected(const std::string& card) const;
    // Held and committed withdrawals today: what counts toward the limit.
    [[nodiscard]] Money taken_today(const std::string& card) const;
    [[nodiscard]] std::size_t open_sessions() const noexcept { return sessions_.size(); }

    [[nodiscard]] PinReply verify(const std::string& card, const PinBlock& pin) override;
    [[nodiscard]] BalanceReply available(const std::string& session) override;
    [[nodiscard]] BankStatus hold(const std::string& session, const TxnId& id, Money amount) override;
    [[nodiscard]] BankStatus expect(const std::string& session, const TxnId& id, Money amount) override;
    [[nodiscard]] BankStatus commit(const TxnId& id) override;
    [[nodiscard]] BankStatus release(const TxnId& id) override;
    // Erasing a session that is not there does nothing, so this is safe to
    // repeat, and it cannot throw.
    void end(const std::string& session) noexcept override { sessions_.erase(session); }

private:
    // One customer's account: their PIN (kept here, at the "bank", never in
    // the Atm), money, daily limit, and the count of wrong PINs in a row.
    struct Account {
        std::string pin;
        Money balance;
        Money daily_limit;
        int wrong = 0;
        bool blocked = false;
    };
    // One table holds both kinds of request, told apart by `deposit`. Each
    // starts held and ends committed (money taken, or credited) or released
    // (nothing moves), and never moves on from either. A release for an id
    // never seen makes one that is released from the start.
    enum class HoldState { held, committed, released };
    struct Hold {
        std::string card;  // empty for a release of an id never held
        Money amount;
        HoldState state = HoldState::held;
        bool deposit = false;          // an expected deposit, not a hold on money
        std::chrono::sys_days day{};  // the day it was made: it counts toward that day
    };

    // True if this call must fail; then applied says whether to do it first.
    bool failing(BankCall call, bool& applied);
    // hold and expect, which differ only in the checks before a new entry.
    BankStatus reserve(BankCall call, const std::string& session, const TxnId& id, Money amount, bool deposit);
    // Today's date: floor<days> rounds the time down to midnight (UTC), so
    // 23:59 and 00:01 on the next day give different days.
    [[nodiscard]] std::chrono::sys_days today() const { return std::chrono::floor<std::chrono::days>(clock_->now()); }

    // Each std::map is a sorted table from a key to a value. Keeping holds_
    // by TxnId is what makes a repeat recognisable: the same id finds the
    // same entry, so it is not reserved twice.
    unsigned pin_key_;
    const Clock* clock_;
    std::map<std::string, Account> accounts_;  // card -> account
    std::map<std::string, std::string> sessions_;  // session -> card
    std::map<TxnId, Hold> holds_;
    std::map<BankCall, bool> failures_;  // the fail_next switches still waiting
    int next_session_ = 1;               // sessions are named "s-1", "s-2", ...
};
// [/snippet:fake-bank]

}  // namespace atm
