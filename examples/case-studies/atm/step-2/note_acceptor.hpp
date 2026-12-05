#pragma once

#include <optional>
#include <stdexcept>

namespace atm {

// [snippet:acceptor]
// How a store ended, as the hardware reports it: the deposit's version of
// DispenseStatus.
enum class StoreStatus {
    stored,  // every note in escrow moved into the store
    failed,  // nothing moved: the notes are still in escrow
    jammed,  // stopped part way: how many notes reached the store is not known
};

// The deposit module's driver, as the ATM sees it. Notes wait in escrow,
// where they can still be given back, until store moves them into the
// store, from which they cannot. One denomination, the same as the
// cassette; deposited notes are not given out again. An interface, like
// CashDispenser: FakeAcceptor implements it here.
class NoteAcceptor {
public:
    virtual ~NoteAcceptor() = default;
    // Takes the notes in the slot into escrow, and returns how many it
    // accepted. Notes it cannot read go straight back.
    [[nodiscard]] virtual int take_in() = 0;
    // Moves the notes in escrow into the store. A note that reaches the
    // store cannot be given back; after `failed` they are all still in
    // escrow, and after `jammed` nobody knows where each one is.
    [[nodiscard]] virtual StoreStatus store() = 0;
    // Gives the notes in escrow back to the customer.
    virtual void give_back() = 0;

protected:
    // As for the other interfaces: only derived classes may build or copy one.
    NoteAcceptor() = default;
    NoteAcceptor(const NoteAcceptor&) = default;
    NoteAcceptor& operator=(const NoteAcceptor&) = default;
};
// [/snippet:acceptor]

// [snippet:fake-acceptor]
// A stand-in for the hardware. put is the customer putting notes in the
// slot. It can be told how its next store ends. It counts notes in four
// places, slot -> escrow -> store (or back to the customer), so a test can
// check where every note went.
class FakeAcceptor final : public NoteAcceptor {
public:
    // Adds notes to the slot; they are not counted until take_in. Throws
    // std::invalid_argument for a negative count.
    void put(int notes) {
        if (notes < 0) throw std::invalid_argument("cannot put in fewer than no notes");
        slot_ += notes;
    }
    // For a jam, notes_in says how many notes reached the store before it
    // stopped; the rest are stuck in the machine. The ATM cannot see it.
    // Only the next store: store() clears the setting once used.
    void fail_next(StoreStatus how, int notes_in = 0) {
        next_ = how;
        jam_in_ = notes_in;
    }
    [[nodiscard]] int in_store() const noexcept { return stored_; }
    [[nodiscard]] int given_back() const noexcept { return returned_; }
    [[nodiscard]] int in_escrow() const noexcept { return escrow_; }

    // Everything in the slot moves to escrow. The fake reads every note,
    // so none goes straight back. Returns the total now in escrow.
    [[nodiscard]] int take_in() override {
        escrow_ += slot_;
        slot_ = 0;
        return escrow_;
    }
    // Same pattern as FakeDispenser::dispense: the outcome a test chose,
    // or "stored" if none, used once.
    [[nodiscard]] StoreStatus store() override {
        const StoreStatus how = next_.value_or(StoreStatus::stored);
        next_.reset();
        if (how == StoreStatus::failed) return how;  // nothing moved: the notes stay in escrow
        // Stored: every note in escrow arrives. Jammed: only jam_in_ do.
        const int in = how == StoreStatus::stored ? escrow_ : jam_in_;
        if (in > escrow_) throw std::invalid_argument("a jam cannot store more notes than were in escrow");
        stored_ += in;
        escrow_ = 0;  // after a jam, the rest are stuck: not in escrow, not given back
        return how;
    }
    // Escrow empties into the customer's hand.
    void give_back() override {
        returned_ += escrow_;
        escrow_ = 0;
    }

private:
    int slot_ = 0;                     // put in by the customer, not yet taken in
    int escrow_ = 0;                   // counted, and can still go back
    int stored_ = 0;                   // in the store for good, ever
    int returned_ = 0;                 // given back to customers, ever
    std::optional<StoreStatus> next_;  // empty: the next store works
    int jam_in_ = 0;                   // notes that reach the store in the next jam
};
// [/snippet:fake-acceptor]

}  // namespace atm
