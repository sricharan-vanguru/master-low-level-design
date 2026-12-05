#pragma once

#include <optional>
#include <stdexcept>

namespace atm {

// [snippet:dispenser]
// How a dispense ended, as the hardware reports it.
enum class DispenseStatus {
    dispensed,  // every note was counted out and presented to the customer
    failed,     // nothing left the cassette: a pick failure before the first note
    jammed,     // stopped part way: how many notes left the machine is not known
};

// The cash dispenser's driver, as the ATM sees it. One denomination. An
// interface, like Clock and Bank: FakeDispenser implements it here, and a
// real driver would on a real machine.
class CashDispenser {
public:
    virtual ~CashDispenser() = default;
    // How many notes are in the cassette, so the ATM can refuse an amount
    // it cannot give before asking the bank for anything.
    [[nodiscard]] virtual int notes_left() const noexcept = 0;
    // Counts out notes and presents them. Throws only for a programming
    // error, such as more notes than are left.
    [[nodiscard]] virtual DispenseStatus dispense(int notes) = 0;

protected:
    CashDispenser() = default;
    CashDispenser(const CashDispenser&) = default;
    CashDispenser& operator=(const CashDispenser&) = default;
};
// [/snippet:dispenser]

// [snippet:fake-dispenser]
// A stand-in for the hardware. It can be told how its next dispense ends.
// It never fails on its own: only fail_next makes a dispense go wrong.
class FakeDispenser final : public CashDispenser {
public:
    // A cassette loaded with `notes` notes. Throws std::invalid_argument
    // for a negative count.
    explicit FakeDispenser(int notes) : left_(notes) {
        if (notes < 0) throw std::invalid_argument("a cassette cannot hold fewer than no notes");
    }

    // How the next dispense ends. For a jam, notes_out says how many
    // notes reached the customer before it stopped; the ATM cannot see it.
    // Only the next dispense: dispense() clears the setting once used.
    void fail_next(DispenseStatus how, int notes_out = 0) {
        next_ = how;
        jam_out_ = notes_out;
    }
    // How many notes have left the machine in total, for the checks.
    [[nodiscard]] int presented() const noexcept { return presented_; }

    [[nodiscard]] int notes_left() const noexcept override { return left_; }
    // Asking for fewer than one note, or more than are left, is a
    // programming error, so it throws (the Atm checks notes_left first).
    [[nodiscard]] DispenseStatus dispense(int notes) override {
        if (notes < 1 || notes > left_) throw std::invalid_argument("cannot dispense that many notes");
        // The outcome a test set with fail_next, or "dispensed" if none was
        // set: value_or gives the optional's value, or the fallback when it
        // is empty. reset() empties it, so the failure happens only once.
        const DispenseStatus how = next_.value_or(DispenseStatus::dispensed);
        next_.reset();
        // How many notes actually left: all of them, the number the test
        // chose for a jam, or none for a failure. Two `?:` in a row read
        // as "if dispensed then notes, else if jammed then jam_out_, else 0".
        const int out = how == DispenseStatus::dispensed ? notes : how == DispenseStatus::jammed ? jam_out_ : 0;
        if (out > notes) throw std::invalid_argument("a jam cannot let out more notes than were asked for");
        // Only `how` goes back to the ATM; `out` stays inside the fake,
        // where a test, playing the operator who counts, can read it.
        left_ -= out;
        presented_ += out;
        return how;
    }

private:
    int left_;                            // notes still in the cassette
    int presented_ = 0;                   // notes given out, ever
    std::optional<DispenseStatus> next_;  // empty: the next dispense works
    int jam_out_ = 0;                     // notes out in the next jam
};
// [/snippet:fake-dispenser]

}  // namespace atm
