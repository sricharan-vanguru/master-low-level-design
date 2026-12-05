#pragma once

#include <optional>
#include <stdexcept>

namespace atm {

// [snippet:dispenser]
enum class DispenseStatus {
    dispensed,  // every note was counted out and presented to the customer
    failed,     // nothing left the cassette: a pick failure before the first note
    jammed,     // stopped part way: how many notes left the machine is not known
};

// The cash dispenser's driver, as the ATM sees it. One denomination.
class CashDispenser {
public:
    virtual ~CashDispenser() = default;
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
class FakeDispenser final : public CashDispenser {
public:
    explicit FakeDispenser(int notes) : left_(notes) {
        if (notes < 0) throw std::invalid_argument("a cassette cannot hold fewer than no notes");
    }

    // How the next dispense ends. For a jam, notes_out says how many
    // notes reached the customer before it stopped; the ATM cannot see it.
    void fail_next(DispenseStatus how, int notes_out = 0) {
        next_ = how;
        jam_out_ = notes_out;
    }
    [[nodiscard]] int presented() const noexcept { return presented_; }

    [[nodiscard]] int notes_left() const noexcept override { return left_; }
    [[nodiscard]] DispenseStatus dispense(int notes) override {
        if (notes < 1 || notes > left_) throw std::invalid_argument("cannot dispense that many notes");
        const DispenseStatus how = next_.value_or(DispenseStatus::dispensed);
        next_.reset();
        const int out = how == DispenseStatus::dispensed ? notes : how == DispenseStatus::jammed ? jam_out_ : 0;
        if (out > notes) throw std::invalid_argument("a jam cannot let out more notes than were asked for");
        left_ -= out;
        presented_ += out;
        return how;
    }

private:
    int left_;
    int presented_ = 0;
    std::optional<DispenseStatus> next_;
    int jam_out_ = 0;
};
// [/snippet:fake-dispenser]

}  // namespace atm
