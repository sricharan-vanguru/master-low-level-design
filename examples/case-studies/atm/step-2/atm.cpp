#include "atm.hpp"

#include <cstdint>
#include <stdexcept>
#include <utility>

namespace atm {

namespace {
Response not_now() { return {"Not available now."}; }
}  // namespace

Atm::Atm(AtmConfig config, Bank& bank, CashDispenser& dispenser, NoteAcceptor& acceptor, Journal& journal,
         const Clock& clock)
    : config_(std::move(config)),
      bank_(&bank),
      dispenser_(&dispenser),
      acceptor_(&acceptor),
      journal_(&journal),
      clock_(&clock) {
    if (config_.machine_id.empty() || config_.note <= Money{} || config_.max_withdrawal < config_.note ||
        config_.timeout.count() <= 0) {
        throw std::invalid_argument("an ATM needs an id, a positive note, a limit of at least one note, "
                                    "and a positive timeout");
    }
    state_ = resting_state();
}

// [snippet:session]
Response Atm::insert_card(const std::string& card) {
    if (std::holds_alternative<OutOfService>(state_)) return {"Out of service. Take your card.", CardAction::eject};
    if (!std::holds_alternative<Idle>(state_)) return not_now();
    state_ = AwaitingPin{card, clock_->now()};
    return {"Enter your PIN."};
}

Response Atm::enter_pin(const PinBlock& pin) {
    auto* waiting = std::get_if<AwaitingPin>(&state_);
    if (waiting == nullptr) return not_now();
    PinReply reply = bank_->verify(waiting->card, pin);
    switch (reply.result) {
        case PinResult::accepted:
            state_ = Ready{waiting->card, std::move(reply.session), clock_->now()};
            return {"Choose balance, withdrawal, or deposit."};
        case PinResult::wrong_pin:
            waiting->last_input = clock_->now();
            return {"Wrong PIN. " + std::to_string(reply.tries_left) + (reply.tries_left == 1 ? " try" : " tries") +
                    " left."};
        case PinResult::card_retained:
            state_ = resting_state();
            return {"Your card has been kept. Please call your bank.", CardAction::retain};
        case PinResult::card_unknown:
            state_ = resting_state();
            return {"This card cannot be used here. Take your card.", CardAction::eject};
        case PinResult::unavailable:
            break;
    }
    state_ = resting_state();
    return {"The bank is not answering. Take your card.", CardAction::eject};
}

Response Atm::check_balance() {
    auto* ready = std::get_if<Ready>(&state_);
    if (ready == nullptr) return not_now();
    ready->last_input = clock_->now();
    const BalanceReply reply = bank_->available(ready->session);
    if (reply.status == BankStatus::ok) {
        return {"Available: " + to_string(reply.available) + ". You can take out " + to_string(reply.left_today) +
                " more today."};
    }
    if (reply.status == BankStatus::unavailable) return {"The bank is not answering. Try again."};
    end_session();
    return {"Your session has ended. Take your card.", CardAction::eject};
}

Response Atm::cancel() {
    if (std::holds_alternative<Depositing>(state_)) {
        acceptor_->give_back();
        end_session();
        return {"Take your notes and your card.", CardAction::eject};
    }
    if (!std::holds_alternative<AwaitingPin>(state_) && !std::holds_alternative<Ready>(state_)) return not_now();
    end_session();
    return {"Take your card.", CardAction::eject};
}

Response Atm::tick() {
    static_cast<void>(settle());
    const TimePoint now = clock_->now();
    TimePoint last_input = now;
    if (const auto* waiting = std::get_if<AwaitingPin>(&state_)) last_input = waiting->last_input;
    if (const auto* ready = std::get_if<Ready>(&state_)) last_input = ready->last_input;
    if (const auto* depositing = std::get_if<Depositing>(&state_)) last_input = depositing->last_input;
    if (now - last_input < config_.timeout) return {};
    if (std::holds_alternative<Depositing>(state_)) {
        acceptor_->give_back();
        end_session();
        return {"No input for a while. Take your notes and your card.", CardAction::eject};
    }
    end_session();
    return {"No input for a while. Take your card.", CardAction::eject};
}
// [/snippet:session]

// [snippet:withdraw]
Response Atm::withdraw(Money amount) {
    auto* ready = std::get_if<Ready>(&state_);
    if (ready == nullptr) return not_now();
    ready->last_input = clock_->now();
    if (amount <= Money{} || amount.cents % config_.note.cents != 0) {
        return {"Choose a multiple of " + to_string(config_.note) + "."};
    }
    if (amount > config_.max_withdrawal) {
        return {"This machine gives at most " + to_string(config_.max_withdrawal) + " at a time."};
    }
    const std::int64_t notes = amount.cents / config_.note.cents;
    if (notes > dispenser_->notes_left()) {
        return {"This machine has only " + to_string(Money{dispenser_->notes_left() * config_.note.cents}) + " left."};
    }

    // Write ahead: the journal names the withdrawal before the bank hears of it.
    Entry entry = record({next_id(), masked(ready->card), amount}, Stage::holding);
    switch (bank_->hold(ready->session, entry.id, amount)) {
        case BankStatus::ok:
            break;
        case BankStatus::insufficient_funds:
            record(entry, Stage::released);  // the bank said no: nothing is held
            return {"Your account does not have enough money for that."};
        case BankStatus::limit_exceeded:
            record(entry, Stage::released);
            return {"That is more than your daily limit allows."};
        case BankStatus::unknown:
        case BankStatus::conflict:
            record(entry, Stage::released);
            end_session();
            return {"Your session has ended. Take your card.", CardAction::eject};
        case BankStatus::unavailable:
            // The hold may have arrived. Release it; if that fails too,
            // the entry stays at holding and settle releases it later.
            static_cast<void>(finish(entry));
            end_session();
            return {"The bank is not answering. Nothing was taken. Take your card.", CardAction::eject};
    }

    entry = record(entry, Stage::dispensing);
    DispenseStatus how = DispenseStatus::jammed;
    try {
        how = dispenser_->dispense(static_cast<int>(notes));
    } catch (...) {
        // Whatever went wrong, only a count of the cassette can say
        // whether notes left: treat it as a jam.
    }

    Response response;
    switch (how) {
        case DispenseStatus::dispensed:
            // The cash is out, so the hold must be committed. If the bank
            // does not answer, the entry stays at dispensed for settle.
            static_cast<void>(finish(record(entry, Stage::dispensed)));
            response = {"Take your card, then your cash.", CardAction::eject, amount};
            break;
        case DispenseStatus::failed:
            static_cast<void>(finish(record(entry, Stage::not_dispensed)));
            response = {"The machine could not give cash. Nothing was taken. Take your card.", CardAction::eject};
            break;
        case DispenseStatus::jammed:
            record(entry, Stage::jammed);  // the hold stays until an operator counts
            response = {"The machine could not finish. You will not pay for cash you did not get. Take your card.",
                        CardAction::eject};
            break;
    }
    end_session();
    return response;
}
// [/snippet:withdraw]

// [snippet:deposit]
// The first half of a deposit: count the notes into escrow and show the
// total. Nothing is written to the journal and the bank hears nothing
// yet, because nothing has happened that cannot be undone: cancel or the
// timeout just gives the notes back. Allowed only in Ready.
Response Atm::deposit() {
    auto* ready = std::get_if<Ready>(&state_);
    if (ready == nullptr) return not_now();
    ready->last_input = clock_->now();
    const int notes = acceptor_->take_in();
    if (notes < 1) return {"No notes were accepted."};  // stays in Ready
    const Money amount{notes * config_.note.cents};  // 7 notes of 20.00: 14000 cents
    // Ready becomes Depositing. The card and session strings are moved
    // (not copied) out of Ready into the new state; the new Depositing is
    // built before the assignment destroys the Ready, so the moves are
    // safe, and `ready` must not be used after this line.
    state_ = Depositing{std::move(ready->card), std::move(ready->session), notes, clock_->now()};
    return {"You put in " + to_string(amount) + ". Confirm or cancel."};
}

// The second half: the customer said yes. The same three moves as a
// withdrawal, in the same order: a request the bank can refuse (expect),
// the step that cannot be undone (store), then commit or release, which
// are safe to repeat. Every way out ends the session. Allowed only in
// Depositing.
Response Atm::confirm() {
    auto* depositing = std::get_if<Depositing>(&state_);
    if (depositing == nullptr) return not_now();
    const Money amount{depositing->notes * config_.note.cents};

    // Write ahead, as for a withdrawal: the bank hears of the deposit
    // before the notes move, and the journal before the bank.
    Entry entry = record({next_id(), masked(depositing->card), amount}, Stage::expecting);
    switch (bank_->expect(depositing->session, entry.id, amount)) {
        case BankStatus::ok:
            break;  // the bank expects it: go on to the store
        case BankStatus::unavailable:
            // finish sees expecting and sends a release; if that is lost
            // too, the entry stays at expecting and settle tries again.
            static_cast<void>(finish(entry));  // it may have arrived: release it
            acceptor_->give_back();
            end_session();
            return {"The bank is not answering. Take your notes and your card.", CardAction::eject};
        case BankStatus::unknown:
        case BankStatus::conflict:
        case BankStatus::insufficient_funds:  // not sent for a deposit
        case BankStatus::limit_exceeded:      // nor this: the limit is on cash out
            // All are listed so the switch names every status. The bank
            // refused, or the session is not what the ATM thinks: nothing
            // is expected under this id for this deposit, so it is recorded
            // as released without a release request, as a withdrawal does.
            record(entry, Stage::released);
            acceptor_->give_back();
            end_session();
            return {"Your session has ended. Take your notes and your card.", CardAction::eject};
    }

    // The step that cannot be undone. Until it starts, the notes can go
    // back; once it has, only the store knows where they are.
    entry = record(entry, Stage::storing);
    // Start from the worst case: if store throws, `how` stays jammed.
    StoreStatus how = StoreStatus::jammed;
    try {
        how = acceptor_->store();
    } catch (...) {
        // As for the dispenser: only a count can say where the notes are.
    }

    Response response;
    switch (how) {
        case StoreStatus::stored:
            // The bank is told to credit it. If it does not answer, the
            // entry stays at stored, and settle asks again.
            static_cast<void>(finish(record(entry, Stage::stored)));
            response = {"Deposited " + to_string(amount) + ". Take your card.", CardAction::eject};
            break;
        case StoreStatus::failed:
            // Nothing moved: the notes go back first, then the expected
            // deposit is released.
            acceptor_->give_back();
            static_cast<void>(finish(record(entry, Stage::not_stored)));
            response = {"The machine could not take your notes. Take your notes and your card.", CardAction::eject};
            break;
        case StoreStatus::jammed:
            record(entry, Stage::store_jammed);  // an operator counts the store
            response = {"The machine could not finish. Your bank will credit what reached the store. Take your card.",
                        CardAction::eject};
            break;
    }
    end_session();  // after a store jam, resting_state() is OutOfService
    return response;
}
// [/snippet:deposit]

// [snippet:settle]
TxnId Atm::next_id() const {
    std::string number = std::to_string(journal_->started() + 1);
    if (number.size() < 6) number.insert(0, 6 - number.size(), '0');
    return config_.machine_id + "-" + number;
}

Entry Atm::record(Entry entry, Stage stage) {
    entry.stage = stage;
    entry.at = clock_->now();
    journal_->append(entry);
    return entry;
}

bool Atm::finish(const Entry& last) {
    if (last.stage == Stage::dispensed || last.stage == Stage::stored) {
        if (bank_->commit(last.id) != BankStatus::ok) return false;
        record(last, Stage::committed);
        return true;
    }
    if (last.stage == Stage::holding || last.stage == Stage::not_dispensed || last.stage == Stage::expecting ||
        last.stage == Stage::not_stored) {
        if (bank_->release(last.id) != BankStatus::ok) return false;
        record(last, Stage::released);
        return true;
    }
    return false;  // final already, or waiting for an operator
}

std::size_t Atm::settle() {
    for (const Entry& entry : journal_->open()) static_cast<void>(finish(entry));
    return journal_->open().size();
}

void Atm::resolve(const TxnId& id, bool cash_moved) {
    for (const Entry& entry : journal_->open()) {
        if (entry.id != id || !needs_operator(entry.stage)) continue;
        const bool deposit = entry.stage == Stage::storing || entry.stage == Stage::store_jammed;
        const Stage moved = deposit ? Stage::stored : Stage::dispensed;
        const Stage not_moved = deposit ? Stage::not_stored : Stage::not_dispensed;
        static_cast<void>(finish(record(entry, cash_moved ? moved : not_moved)));
        if (std::holds_alternative<OutOfService>(state_)) state_ = resting_state();
        return;
    }
    throw std::invalid_argument("no withdrawal waits for an operator under " + id);
}

void Atm::end_session() {
    if (const auto* ready = std::get_if<Ready>(&state_)) bank_->end(ready->session);
    if (const auto* depositing = std::get_if<Depositing>(&state_)) bank_->end(depositing->session);
    state_ = resting_state();
}

State Atm::resting_state() const {
    for (const Entry& entry : journal_->open()) {
        if (needs_operator(entry.stage)) return OutOfService{"cash to count for " + entry.id};
    }
    if (dispenser_->notes_left() < 1) return OutOfService{"no cash"};
    return Idle{};
}
// [/snippet:settle]

}  // namespace atm
