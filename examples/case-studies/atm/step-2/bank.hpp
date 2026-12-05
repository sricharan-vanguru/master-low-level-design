#pragma once

#include <string>

#include "money.hpp"
#include "pin.hpp"

namespace atm {

// [snippet:bank]
// The ATM's id for one movement of money: the machine's id and a
// sequence number, such as "atm-7-000042". The bank keys holds by it,
// which makes commit and release safe to repeat after a lost reply or a
// restart.
using TxnId = std::string;

// What the bank says about a card and a PIN. Unchanged from step 1.
enum class PinResult {
    accepted,
    wrong_pin,      // tries_left says how many are left
    card_retained,  // too many wrong PINs, or a blocked card: keep the card
    card_unknown,   // not a card this bank knows
    unavailable,    // no answer
};

// The whole answer to verify. Each member starts with a safe default, so
// `return {};` means "no answer" and `{PinResult::card_unknown}` fills in
// only the first member. Only some members mean something for each result.
struct PinReply {
    PinResult result = PinResult::unavailable;
    std::string session{};  // when accepted: names this card's session at the bank
    int tries_left = 0;   // when wrong_pin
};

// The answer to every request about money. Step 2 adds limit_exceeded.
// unavailable is the one to think hardest about: the request may have
// been done and only the reply lost, so the ATM must be able to send it
// again safely.
enum class BankStatus {
    ok,
    insufficient_funds,  // a hold for more than is available
    limit_exceeded,      // a hold that would take this card past its daily limit

    unknown,             // no such session, or no such transaction
    conflict,            // the transaction already ended the other way
    unavailable,         // no answer: the request may or may not have been applied
};

// The answer to available: a status, and two amounts when it is ok.
struct BalanceReply {
    BankStatus status = BankStatus::unavailable;
    Money available{};   // the balance less the money on hold, when ok
    Money left_today{};  // how much more this card may take out today, when ok
};

// The ATM's view of its bank. Network failures are answers
// (unavailable), not exceptions; an implementation throws only for a
// programming error, such as a hold for zero. An interface (every function
// is `= 0`): FakeBank implements it for the demo and the tests, and a real
// network client would implement it in production.
class Bank {
public:
    virtual ~Bank() = default;

    // The bank counts wrong PINs per card, across every ATM, and says
    // when the ATM must keep the card.
    [[nodiscard]] virtual PinReply verify(const std::string& card, const PinBlock& pin) = 0;
    // The money the customer can use now, and what is left of today's
    // limit. Needs the session that an accepted verify returned.
    [[nodiscard]] virtual BalanceReply available(const std::string& session) = 0;

    // Reserves amount under id. A repeat with the same id and amount is
    // ok and reserves nothing more. A hold for an id already released is
    // a conflict, so a hold that arrives late cannot reserve money again.
    // The bank keeps the daily limit: a card's holds and withdrawals on
    // one day, at every ATM, may not pass it. A released hold does not
    // count.
    [[nodiscard]] virtual BankStatus hold(const std::string& session, const TxnId& id, Money amount) = 0;
    // Announces a deposit under id. Nothing is credited until commit. A
    // repeat and a late arrival are treated as for hold. It is the deposit's
    // version of hold: the step before the notes move, which the bank can
    // still refuse and the ATM can still undo with release.
    [[nodiscard]] virtual BankStatus expect(const std::string& session, const TxnId& id, Money amount) = 0;
    // Takes the held money for good, or credits the expected deposit.
    // Safe to repeat.
    [[nodiscard]] virtual BankStatus commit(const TxnId& id) = 0;
    // Gives the held money back, or forgets the expected deposit. Safe to
    // repeat, and ok for an id the bank has never seen: the request that
    // the ATM sent may not have arrived. A conflict after a commit.
    [[nodiscard]] virtual BankStatus release(const TxnId& id) = 0;

    // Closes a session. noexcept and no result: ending a session must
    // always "work" from the ATM's side, even if the message is lost.
    virtual void end(const std::string& session) noexcept = 0;

protected:
    // Only derived classes may build or copy a Bank.
    Bank() = default;
    Bank(const Bank&) = default;
    Bank& operator=(const Bank&) = default;
};
// [/snippet:bank]

}  // namespace atm
