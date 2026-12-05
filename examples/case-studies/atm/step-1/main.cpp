// CS-07 step 1 demo: a session with a wrong PIN, a withdrawal, a commit
// whose reply is lost, and a jam that an operator settles after a restart.

#include <chrono>
#include <iostream>
#include <string>
#include <variant>

#include "atm.hpp"
#include "fake_bank.hpp"

using namespace atm;
using namespace std::chrono;

namespace {

void show(const std::string& event, const Response& response) {
    std::cout << event << ": " << response.text;
    if (response.card == CardAction::eject) std::cout << " [card out]";
    if (response.card == CardAction::retain) std::cout << " [card kept]";
    if (response.cash > Money{}) std::cout << " [cash " << to_string(response.cash) << "]";
    std::cout << "\n";
}

void show_bank(const FakeBank& bank, const std::string& card) {
    std::cout << "  bank: balance " << to_string(bank.balance(card)) << ", on hold " << to_string(bank.held(card))
              << "\n";
}

void show_state(const Atm& machine) {
    if (const auto* out = std::get_if<OutOfService>(&machine.state())) {
        std::cout << "  atm: out of service (" << out->reason << ")\n";
    } else if (std::holds_alternative<Idle>(machine.state())) {
        std::cout << "  atm: idle\n";
    }
}

}  // namespace

int main() {
    // [snippet:demo]
    // The composition root owns everything, and declares each object
    // before the objects that refer to it.
    // Local objects are destroyed in reverse order, so the two Atms
    // (declared after their parts) go first, while the bank, dispenser,
    // journal, and clock they point at still exist.
    constexpr unsigned pin_key = 0x5a;  // shared by the toy PIN pad and the fake bank
    // 2 March 2026, 09:00: sys_days is a date, and + 9h adds nine hours.
    ManualClock clock(sys_days{year{2026} / 3 / 2} + 9h);
    FakeBank bank(pin_key);
    FakeDispenser dispenser(50);  // 50 notes of 20.00
    Journal journal;
    const std::string card = "4000001234567899";
    bank.open_account(card, "4321", dollars(300));

    // id, note, limit, timeout. 30s is 30 seconds (std::chrono literal).
    const AtmConfig config{"atm-7", dollars(20), dollars(400), 30s};
    Atm machine(config, bank, dispenser, journal, clock);
    static_cast<void>(machine.settle());  // at start-up: nothing to finish yet

    // show prints the event's name and the response. One wrong PIN, then
    // the right one, a balance, a refused amount, and a good withdrawal.
    show("insert card", machine.insert_card(card));
    show("enter 1111", machine.enter_pin(toy::seal("1111", pin_key)));
    show("enter 4321", machine.enter_pin(toy::seal("4321", pin_key)));
    show("balance", machine.check_balance());
    // `{13000}` is Money{13000}, that is 130.00: not whole 20.00 notes.
    show("withdraw 130.00", machine.withdraw({13000}));
    show("withdraw 120.00", machine.withdraw(dollars(120)));
    show_bank(bank, card);

    std::cout << "the bank's reply to the next commit is lost:\n";
    // true: the bank commits, then the reply is lost, so the ATM sees
    // unavailable and the entry stays at dispensed.
    bank.fail_next(BankCall::commit, true);
    static_cast<void>(machine.insert_card(card));
    static_cast<void>(machine.enter_pin(toy::seal("4321", pin_key)));
    show("withdraw 40.00", machine.withdraw(dollars(40)));
    std::cout << "  journal: " << journal.open().size() << " open, " << journal.open().front().id << " "
              << to_string(journal.open().front().stage) << "\n";
    // One second later the timer ticks; tick calls settle, which sends the
    // commit again. The bank says ok, because the id is already committed.
    clock.advance(1s);
    static_cast<void>(machine.tick());
    std::cout << "  after a tick: " << journal.open().size() << " open\n";
    show_bank(bank, card);

    std::cout << "the dispenser jams, with every note still inside:\n";
    dispenser.fail_next(DispenseStatus::jammed, 0);  // a jam with 0 notes out
    static_cast<void>(machine.insert_card(card));
    static_cast<void>(machine.enter_pin(toy::seal("4321", pin_key)));
    show("withdraw 100.00", machine.withdraw(dollars(100)));
    show_state(machine);
    show_bank(bank, card);
    show("insert card", machine.insert_card(card));  // out of service: the card comes back

    // A second Atm on the same journal plays the machine after a reboot.
    // (The first one still exists but is not used again.)
    std::cout << "the ATM restarts on the same journal:\n";
    Atm restarted(config, bank, dispenser, journal, clock);
    std::cout << "  settle: " << restarted.settle() << " still open\n";
    show_state(restarted);
    std::cout << "an operator counts the cassette; the notes are all there:\n";
    // false: no cash left the machine, so the 100.00 hold is released.
    restarted.resolve("atm-7-000003", false);
    show_state(restarted);
    show_bank(bank, card);
    std::cout << "cash given out: " << dispenser.presented() << " notes, " << dispenser.notes_left() << " left\n";
    // [/snippet:demo]
}
