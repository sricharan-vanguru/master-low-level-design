#pragma once

// Step 1: card, PIN, balance, and withdrawal, with a bank that may not
// answer, a dispenser that may jam, and a journal that lets a restarted
// ATM finish what it started.

#include <chrono>
#include <cstddef>
#include <string>
#include <variant>

#include "bank.hpp"
#include "clock.hpp"
#include "dispenser.hpp"
#include "journal.hpp"
#include "money.hpp"
#include "pin.hpp"

namespace atm {

// [snippet:states]
// Each state holds only what exists in it. A session at the bank exists
// only in Ready, so no other state can keep one by mistake.
struct Idle {};  // no card: nothing to remember
struct AwaitingPin {
    std::string card;      // the whole card number, sent to the bank with the PIN
    TimePoint last_input;  // when the customer last did something, for the timeout
};
struct Ready {
    std::string card;
    std::string session;  // the bank's name for this signed-in session
    TimePoint last_input;
};
struct OutOfService {
    std::string reason;  // for the operator, such as "no cash"
};

// A std::variant holds exactly one of the listed types at a time, and
// knows which. Assigning a new state destroys the old one, with its data:
// moving from Ready to Idle throws the session away. std::get_if and
// std::holds_alternative ask which state it is in.
using State = std::variant<Idle, AwaitingPin, Ready, OutOfService>;
// [/snippet:states]

// [snippet:response]
// What the card reader should do: nothing, give the card back, or keep it.
enum class CardAction { none, eject, retain };

// What the customer sees and gets after an event. The card comes out
// before the cash: people forget a card once they have their money.
struct Response {
    std::string text;
    CardAction card = CardAction::none;
    Money cash{};  // presented once the card is taken; zero when no cash
};
// [/snippet:response]

// [snippet:config]
// The settings of one machine, with defaults. The demo and the tests
// write `AtmConfig{"atm-7", dollars(20), dollars(400), 30s}`, which fills
// the members in the order they are declared.
struct AtmConfig {
    std::string machine_id = "atm-1";
    Money note = dollars(20);             // the one denomination in the cassette
    Money max_withdrawal = dollars(400);  // this machine's limit for one withdrawal
    std::chrono::seconds timeout{30};     // a session with no input for this long ends
};
// [/snippet:config]

// [snippet:atm]
// The controller of one ATM. Events come from the card reader, the PIN
// pad, and the buttons, and tick comes from a timer. One session at a
// time. Not thread-safe: one thread delivers every event.
class Atm {
public:
    // Reads the journal: if a withdrawal was left where only an operator
    // can finish it, the ATM starts out of service. It makes no call to
    // the bank; call settle once it is built. bank, dispenser, journal,
    // and clock are not owned and must outlive the Atm. Throws
    // std::invalid_argument for a config with no id, a note that is not
    // positive, a limit below one note, or a timeout that is not positive.
    Atm(AtmConfig config, Bank& bank, CashDispenser& dispenser, Journal& journal, const Clock& clock);

    // One function per event, allowed only in the state named beside it.
    // In any other state it changes nothing and says "Not available now."
    // (insert_card in an out-of-service machine gives the card back).
    Response insert_card(const std::string& card);  // Idle
    Response enter_pin(const PinBlock& pin);        // AwaitingPin
    Response check_balance();                       // Ready
    Response withdraw(Money amount);                // Ready
    Response cancel();                              // AwaitingPin or Ready
    // About once a second: settles, then ends a session that has had no
    // input for the timeout. The text is empty if nothing happened.
    Response tick();

    // Finishes every open withdrawal that software can finish: commits a
    // hold whose cash left the machine, and releases one whose cash did
    // not, or may never have been held. Safe to repeat. Returns how many
    // withdrawals are still open.
    std::size_t settle();

    // For an operator who has counted the cassette after a jam, or after
    // a crash while notes were being counted out. Throws
    // std::invalid_argument unless id is open and waits for an operator.
    void resolve(const TxnId& id, bool cash_left_machine);

    // For the demo and the tests, to see which state the machine is in.
    [[nodiscard]] const State& state() const noexcept { return state_; }

private:
    [[nodiscard]] TxnId next_id() const;
    Entry record(Entry entry, Stage stage);  // appends entry at stage, now; returns it
    bool finish(const Entry& last);          // commits or releases; false if it could not
    void end_session();                      // ends the bank session, if any, and rests
    [[nodiscard]] State resting_state() const;

    // The four parts are held by plain pointer: the Atm uses them but does
    // not own them, so it never deletes them. Pointers rather than
    // reference members, which would stop an Atm from being assigned. They
    // are never null: the constructor takes references and keeps their
    // addresses.
    AtmConfig config_;
    Bank* bank_;
    CashDispenser* dispenser_;
    Journal* journal_;
    const Clock* clock_;
    State state_;  // the only place the machine's state lives
};
// [/snippet:atm]

}  // namespace atm
