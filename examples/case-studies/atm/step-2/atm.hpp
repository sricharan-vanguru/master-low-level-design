#pragma once

// Step 2: step 1, with a daily limit that the bank keeps, and deposits
// through a note acceptor with an escrow.

#include <chrono>
#include <cstddef>
#include <string>
#include <variant>

#include "bank.hpp"
#include "clock.hpp"
#include "dispenser.hpp"
#include "journal.hpp"
#include "money.hpp"
#include "note_acceptor.hpp"
#include "pin.hpp"


namespace atm {

// [snippet:states]
// Each state holds only what exists in it. A session at the bank exists
// only in Ready and Depositing, so no other state can keep one by mistake.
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
struct Depositing {  // notes in escrow, waiting for confirm or cancel
    std::string card;
    std::string session;  // still open: confirm needs it to tell the bank
    int notes = 0;        // notes now in escrow (the amount is notes times the note's value)
    TimePoint last_input;
};
struct OutOfService {
    std::string reason;  // for the operator, such as "no cash"
};

// A std::variant holds exactly one of the listed types at a time, and
// knows which. Assigning a new state destroys the old one, with its data.
// Step 2 adds one alternative, Depositing; each event still begins by
// asking, with std::get_if or std::holds_alternative, which state it is in.
using State = std::variant<Idle, AwaitingPin, Ready, Depositing, OutOfService>;
// [/snippet:states]

// [snippet:response]
enum class CardAction { none, eject, retain };

// What the customer sees and gets after an event. The card comes out
// before the cash: people forget a card once they have their money.
struct Response {
    std::string text;
    CardAction card = CardAction::none;
    Money cash{};  // presented once the card is taken
};
// [/snippet:response]

// [snippet:config]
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
    // Reads the journal: if a withdrawal or a deposit was left where only
    // an operator can finish it, the ATM starts out of service. It makes
    // no call to the bank; call settle once it is built. bank, dispenser,
    // acceptor, journal, and clock are not owned and must outlive the
    // Atm. Throws
    // std::invalid_argument for a config with no id, a note that is not
    // positive, a limit below one note, or a timeout that is not positive.
    Atm(AtmConfig config, Bank& bank, CashDispenser& dispenser, NoteAcceptor& acceptor, Journal& journal,
        const Clock& clock);

    Response insert_card(const std::string& card);
    Response enter_pin(const PinBlock& pin);
    Response check_balance();
    Response withdraw(Money amount);
    // Takes the notes in the slot into escrow and asks the customer to
    // confirm. Then confirm stores and credits them, and cancel (or the
    // timeout) gives them back.
    Response deposit();
    Response confirm();
    Response cancel();
    // About once a second: settles, then ends a session that has had no
    // input for the timeout. The text is empty if nothing happened.
    Response tick();

    // Finishes every open withdrawal and deposit that software can
    // finish: commits one whose notes moved, and releases one whose notes
    // did not, or that the bank may never have heard of. Safe to repeat.
    // Returns how many are still open.
    std::size_t settle();

    // For an operator who has counted the cassette or the store after a
    // jam, or after a crash while notes were moving. cash_moved says
    // whether the notes left the machine (a withdrawal) or reached the
    // store (a deposit). Throws std::invalid_argument unless id is open
    // and waits for an operator.
    void resolve(const TxnId& id, bool cash_moved);

    [[nodiscard]] const State& state() const noexcept { return state_; }

private:
    [[nodiscard]] TxnId next_id() const;
    Entry record(Entry entry, Stage stage);  // appends entry at stage, now; returns it
    bool finish(const Entry& last);          // commits or releases; false if it could not
    void end_session();                      // ends the bank session, if any, and rests
    [[nodiscard]] State resting_state() const;

    AtmConfig config_;
    Bank* bank_;
    CashDispenser* dispenser_;
    NoteAcceptor* acceptor_;
    Journal* journal_;
    const Clock* clock_;
    State state_;
};
// [/snippet:atm]

}  // namespace atm
