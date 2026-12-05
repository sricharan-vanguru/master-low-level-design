#include "atm.hpp"

#include <cstdint>
#include <stdexcept>
#include <utility>

namespace atm {

namespace {
Response not_now() { return {"Not available now."}; }
}  // namespace

Atm::Atm(AtmConfig config, Bank& bank, CashDispenser& dispenser, Journal& journal, const Clock& clock)
    : config_(std::move(config)), bank_(&bank), dispenser_(&dispenser), journal_(&journal), clock_(&clock) {
    if (config_.machine_id.empty() || config_.note <= Money{} || config_.max_withdrawal < config_.note ||
        config_.timeout.count() <= 0) {
        throw std::invalid_argument("an ATM needs an id, a positive note, a limit of at least one note, "
                                    "and a positive timeout");
    }
    state_ = resting_state();
}

// [snippet:session]
// A card goes in. Allowed only when Idle; an out-of-service machine gives
// the card straight back. std::holds_alternative<T>(state_) is true when
// the variant currently holds a T. not_now() builds the reply
// {"Not available now."}, and changes nothing.
Response Atm::insert_card(const std::string& card) {
    if (std::holds_alternative<OutOfService>(state_)) return {"Out of service. Take your card.", CardAction::eject};
    if (!std::holds_alternative<Idle>(state_)) return not_now();
    // Replaces Idle with AwaitingPin, keeping a copy of the card number and
    // the time, so the timeout counts from now.
    state_ = AwaitingPin{card, clock_->now()};
    return {"Enter your PIN."};
}

// The PIN, sealed, goes to the bank with the card number, and the bank's
// answer decides what happens. The Atm never sees the PIN itself.
Response Atm::enter_pin(const PinBlock& pin) {
    // std::get_if gives a pointer to the AwaitingPin inside state_ if that
    // is the current state, and nullptr otherwise: one line both checks
    // the state and gives access to its data. The pointer is only good
    // while state_ still holds an AwaitingPin.
    auto* waiting = std::get_if<AwaitingPin>(&state_);
    if (waiting == nullptr) return not_now();
    PinReply reply = bank_->verify(waiting->card, pin);
    switch (reply.result) {
        case PinResult::accepted:
            // The new Ready is built first, copying the card from `waiting`
            // and moving the session string out of the reply; only then
            // does the assignment destroy the AwaitingPin. After this line
            // `waiting` points at nothing and is not used again.
            state_ = Ready{waiting->card, std::move(reply.session), clock_->now()};
            return {"Choose balance or withdrawal."};
        case PinResult::wrong_pin:
            // Stay in AwaitingPin. Only the time of the last input changes;
            // the bank, not the ATM, counts the tries.
            waiting->last_input = clock_->now();
            // "2 tries left", or "1 try left": `?:` picks the word.
            return {"Wrong PIN. " + std::to_string(reply.tries_left) + (reply.tries_left == 1 ? " try" : " tries") +
                    " left."};
        // These end the session. resting_state() is Idle, or OutOfService if
        // a withdrawal waits for an operator or the cassette is empty.
        case PinResult::card_retained:
            state_ = resting_state();
            return {"Your card has been kept. Please call your bank.", CardAction::retain};
        case PinResult::card_unknown:
            state_ = resting_state();
            return {"This card cannot be used here. Take your card.", CardAction::eject};
        case PinResult::unavailable:
            break;  // falls out of the switch to the "not answering" reply below
    }
    // Also reached if reply.result held a value outside the enum: the safe
    // answer is the same as "no answer".
    state_ = resting_state();
    return {"The bank is not answering. Take your card.", CardAction::eject};
}

// Asks the bank what the customer can use. No answer keeps the session
// open, so the customer can try again; any other failure (such as a
// session the bank no longer knows) ends it.
Response Atm::check_balance() {
    auto* ready = std::get_if<Ready>(&state_);
    if (ready == nullptr) return not_now();
    ready->last_input = clock_->now();  // any input restarts the timeout
    const BalanceReply reply = bank_->available(ready->session);
    if (reply.status == BankStatus::ok) return {"Available: " + to_string(reply.available) + "."};
    if (reply.status == BankStatus::unavailable) return {"The bank is not answering. Try again."};
    end_session();
    return {"Your session has ended. Take your card.", CardAction::eject};
}

// The customer gives up, before or after the PIN: the card comes back.
Response Atm::cancel() {
    if (!std::holds_alternative<AwaitingPin>(state_) && !std::holds_alternative<Ready>(state_)) return not_now();
    end_session();
    return {"Take your card.", CardAction::eject};
}

// Called by a timer about once a second. First it finishes any open
// withdrawal that it can (settle), which is how a lost commit is sent
// again. Then it ends a session that has been idle too long.
Response Atm::tick() {
    // settle returns a count that tick does not need; static_cast<void>
    // says the result is ignored on purpose.
    static_cast<void>(settle());
    const TimePoint now = clock_->now();
    // Start from "input just now", which can never time out. That is the
    // answer for Idle and OutOfService, where there is no session to end.
    TimePoint last_input = now;
    // Each pointer is declared inside the `if` condition: the rest of the
    // line runs only if it is not null, and the name exists only there.
    if (const auto* waiting = std::get_if<AwaitingPin>(&state_)) last_input = waiting->last_input;
    if (const auto* ready = std::get_if<Ready>(&state_)) last_input = ready->last_input;
    // now - last_input is how long the customer has been silent. Under the
    // timeout: nothing to do, and an empty Response (text "") says so.
    if (now - last_input < config_.timeout) return {};
    end_session();  // silent for the whole timeout: end it, give the card back
    return {"No input for a while. Take your card.", CardAction::eject};
}
// [/snippet:session]

// [snippet:withdraw]
// Gives the customer `amount` in notes, and makes sure the bank charges
// them exactly once if the cash left the machine, and not at all if it
// did not, whatever fails on the way. Allowed only in Ready. Every path
// returns a Response; no bank or dispenser failure escapes as an
// exception (a dispenser exception is caught and treated as a jam).
Response Atm::withdraw(Money amount) {
    auto* ready = std::get_if<Ready>(&state_);
    if (ready == nullptr) return not_now();
    ready->last_input = clock_->now();
    // Checks that need no one, in order: more than zero and whole notes
    // (`%` is the remainder: 13000 % 2000 is 1000, so 130.00 is refused),
    // the machine's limit, and the notes in the cassette. Each returns
    // early, writes nothing to the journal, and the session stays open.
    if (amount <= Money{} || amount.cents % config_.note.cents != 0) {
        return {"Choose a multiple of " + to_string(config_.note) + "."};
    }
    if (amount > config_.max_withdrawal) {
        return {"This machine gives at most " + to_string(config_.max_withdrawal) + " at a time."};
    }
    const std::int64_t notes = amount.cents / config_.note.cents;  // 12000 / 2000 is 6
    if (notes > dispenser_->notes_left()) {
        return {"This machine has only " + to_string(Money{dispenser_->notes_left() * config_.note.cents}) + " left."};
    }

    // Write ahead: the journal names the withdrawal before the bank hears of it.
    // `{next_id(), masked(ready->card), amount}` builds an Entry with a new
    // id, the card's last four digits, and the amount; record stamps it
    // with the stage and the time, appends it, and returns that entry.
    Entry entry = record({next_id(), masked(ready->card), amount}, Stage::holding);
    switch (bank_->hold(ready->session, entry.id, amount)) {
        case BankStatus::ok:
            break;  // the money is reserved: go on to the dispenser
        case BankStatus::insufficient_funds:
            record(entry, Stage::released);  // the bank said no: nothing is held
            return {"Your account does not have enough money for that."};
        // Two case labels, one action. Either way nothing is held under this
        // id for this withdrawal, so it is recorded as released WITHOUT
        // calling release: after a conflict, that could undo another
        // request's hold. The session is not what the ATM thinks: end it.
        case BankStatus::unknown:
        case BankStatus::conflict:
            record(entry, Stage::released);
            end_session();
            return {"Your session has ended. Take your card.", CardAction::eject};
        case BankStatus::unavailable:
            // The hold may have arrived. Release it; if that fails too,
            // the entry stays at holding and settle releases it later.
            // finish sees the stage holding and sends a release.
            static_cast<void>(finish(entry));
            end_session();
            return {"The bank is not answering. Nothing was taken. Take your card.", CardAction::eject};
    }

    // From here the money is held. Record dispensing BEFORE moving any
    // notes: a power cut during the dispense leaves this as the last
    // entry, and the restarted machine knows an operator must count.
    entry = record(entry, Stage::dispensing);
    // Start from the worst case. If dispense throws, `how` is never
    // assigned and stays jammed. static_cast<int> converts the count of
    // notes to the int that dispense takes; it is at most notes_left(),
    // an int, so it fits.
    DispenseStatus how = DispenseStatus::jammed;
    try {
        how = dispenser_->dispense(static_cast<int>(notes));
    } catch (...) {  // `...` catches an exception of any type
        // Whatever went wrong, only a count of the cassette can say
        // whether notes left: treat it as a jam.
    }

    // Record what happened, then let finish act on it. finish(record(...))
    // appends the stage first and passes the new entry to finish, so the
    // journal says "dispensed" before the commit is sent.
    Response response;
    switch (how) {
        case DispenseStatus::dispensed:
            // The cash is out, so the hold must be committed. If the bank
            // does not answer, the entry stays at dispensed for settle.
            static_cast<void>(finish(record(entry, Stage::dispensed)));
            response = {"Take your card, then your cash.", CardAction::eject, amount};
            break;
        case DispenseStatus::failed:
            // No note left the machine: release the hold. If that fails, settle retries.
            static_cast<void>(finish(record(entry, Stage::not_dispensed)));
            response = {"The machine could not give cash. Nothing was taken. Take your card.", CardAction::eject};
            break;
        case DispenseStatus::jammed:
            record(entry, Stage::jammed);  // the hold stays until an operator counts
            response = {"The machine could not finish. You will not pay for cash you did not get. Take your card.",
                        CardAction::eject};
            break;
    }
    // Every withdrawal that got this far ends the session, whatever the
    // outcome. After a jam, resting_state() is OutOfService.
    end_session();
    return response;
}
// [/snippet:withdraw]

// [snippet:settle]
// The id for the next withdrawal: the machine id and the journal's count
// plus one, padded to six digits. With one withdrawal already started,
// atm-7 gets "atm-7-000002". The count comes from the journal, so it
// carries on after a restart instead of starting again at 1.
TxnId Atm::next_id() const {
    std::string number = std::to_string(journal_->started() + 1);
    // insert(0, count, '0') puts that many '0' characters at the front:
    // "2" becomes "000002".
    if (number.size() < 6) number.insert(0, 6 - number.size(), '0');
    return config_.machine_id + "-" + number;
}

// Appends a copy of `entry` at `stage`, stamped with the time now, and
// returns that copy so the caller can build the next stage from it. The
// parameter is a copy already (taken by value), so the caller's entry is
// not changed. Throws if the journal refuses the entry (a bug).
Entry Atm::record(Entry entry, Stage stage) {
    entry.stage = stage;
    entry.at = clock_->now();
    journal_->append(entry);
    return entry;
}

// The only code that commits or releases. It looks at nothing but the
// stage of the withdrawal's latest entry, so it does the same right thing
// straight after a step, after a restart, or after an operator's count:
//   dispensed                -> commit, then record committed
//   holding or not dispensed -> release, then record released
//   anything else            -> nothing (final, or waiting for an operator)
// Returns true if the bank said ok and the final stage was recorded, and
// false otherwise; the entry then stays open, and the next settle tries
// again. Both requests are safe to repeat, so trying again is harmless.
bool Atm::finish(const Entry& last) {
    if (last.stage == Stage::dispensed) {
        if (bank_->commit(last.id) != BankStatus::ok) return false;
        record(last, Stage::committed);
        return true;
    }
    if (last.stage == Stage::holding || last.stage == Stage::not_dispensed) {
        if (bank_->release(last.id) != BankStatus::ok) return false;
        record(last, Stage::released);
        return true;
    }
    return false;  // final already, or waiting for an operator
}

// Tries finish on every open withdrawal, then counts what is still open.
// journal_->open() returns a new vector of copies, and that temporary
// vector lives until the loop ends, so finish can append to the journal
// while the loop runs without disturbing it.
std::size_t Atm::settle() {
    for (const Entry& entry : journal_->open()) static_cast<void>(finish(entry));
    return journal_->open().size();
}

// The operator has counted. Finds the open entry for `id` that waits for
// an operator, records what the count found (the cash left: dispensed;
// it did not: not dispensed), and lets finish commit or release. Then,
// if the machine was out of service, it works out its state again: it
// stays out of service if another withdrawal still waits or the cassette
// is empty.
void Atm::resolve(const TxnId& id, bool cash_left_machine) {
    for (const Entry& entry : journal_->open()) {
        // `continue` skips to the next entry: not this id, or this id but
        // at a stage software can finish itself.
        if (entry.id != id || !needs_operator(entry.stage)) continue;
        static_cast<void>(finish(record(entry, cash_left_machine ? Stage::dispensed : Stage::not_dispensed)));
        if (std::holds_alternative<OutOfService>(state_)) state_ = resting_state();
        return;  // done: only one entry per id is open
    }
    // The loop found nothing: the id is unknown, final, or not waiting
    // for an operator. That is a mistake by the caller, so it throws.
    throw std::invalid_argument("no withdrawal waits for an operator under " + id);
}

// Ends the bank's session if there is one (only Ready has a session),
// then moves to the resting state. Safe in any state.
void Atm::end_session() {
    if (const auto* ready = std::get_if<Ready>(&state_)) bank_->end(ready->session);
    state_ = resting_state();
}

// Where the machine goes when no session is running: OutOfService while
// any open withdrawal waits for an operator (the reason names the first,
// in id order) or the cassette is empty, and Idle otherwise.
State Atm::resting_state() const {
    for (const Entry& entry : journal_->open()) {
        if (needs_operator(entry.stage)) return OutOfService{"cash to count for " + entry.id};
    }
    if (dispenser_->notes_left() < 1) return OutOfService{"no cash"};
    return Idle{};
}
// [/snippet:settle]

}  // namespace atm
