// CS-07 step 2 demo: a daily limit kept by the bank, a deposit whose
// credit is lost and finished after a restart, and a deposit cancelled.

#include <chrono>
#include <iostream>
#include <memory>
#include <string>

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
    std::cout << "  bank: balance " << to_string(bank.balance(card)) << ", taken today "
              << to_string(bank.taken_today(card)) << "\n";
}

}  // namespace

int main() {
    // [snippet:demo]
    // The same composition root as step 1, with an acceptor, and a bank
    // that reads the same clock to know which day it is. The clock is
    // declared first, because the bank keeps a pointer to it.
    constexpr unsigned pin_key = 0x5a;
    ManualClock clock(sys_days{year{2026} / 3 / 2} + 9h);  // 2 March 2026, 09:00
    FakeBank bank(pin_key, clock);
    FakeDispenser dispenser(50);
    FakeAcceptor acceptor;
    Journal journal;
    const std::string card = "4000001234567899";
    bank.open_account(card, "4321", dollars(900), dollars(500));  // 900.00, limit 500.00 a day

    const AtmConfig config{"atm-7", dollars(20), dollars(400), 30s};
    // The Atm lives in a std::unique_ptr this time, so the demo can destroy
    // it and build a new one in the same variable to play a restart.
    auto machine = std::make_unique<Atm>(config, bank, dispenser, acceptor, journal, clock);
    static_cast<void>(machine->settle());
    // A small local function (a lambda). [&] lets it use `machine` and
    // `card` from here by reference, not as copies, so after the restart
    // it signs in to the new Atm.
    auto sign_in = [&] {
        static_cast<void>(machine->insert_card(card));
        static_cast<void>(machine->enter_pin(toy::seal("4321", pin_key)));
    };

    sign_in();
    show("balance", machine->check_balance());
    show("withdraw 400.00", machine->withdraw(dollars(400)));
    sign_in();
    // 400.00 already taken today, plus 200.00, passes 500.00: the bank
    // refuses, and the session stays open, so the balance needs no new
    // sign-in. The refused try still used an id (atm-7-000002), recorded
    // as holding then released, so the deposit below is atm-7-000003.
    show("withdraw 200.00", machine->withdraw(dollars(200)));
    show("balance", machine->check_balance());

    std::cout << "the customer puts 7 notes in the slot:\n";
    acceptor.put(7);
    show("deposit", machine->deposit());
    std::cout << "the bank does not answer the next commit:\n";
    // No `true`: the commit fails before the bank does anything, so the
    // 140.00 is not credited, and the entry stays at stored.
    bank.fail_next(BankCall::commit);
    show("confirm", machine->confirm());
    std::cout << "  journal: " << journal.open().size() << " open, " << journal.open().front().id << " "
              << to_string(journal.open().front().stage) << "\n";
    show_bank(bank, card);

    std::cout << "the ATM restarts on the same journal:\n";
    // reset() destroys the old Atm first; then a new one is built on the
    // same journal. Its settle finds the deposit at stored and commits it.
    machine.reset();
    machine = std::make_unique<Atm>(config, bank, dispenser, acceptor, journal, clock);
    std::cout << "  settle: " << machine->settle() << " still open\n";
    show_bank(bank, card);

    std::cout << "the next morning:\n";
    clock.advance(hours{24});  // a new day at the bank: the limit starts again
    sign_in();
    show("withdraw 200.00", machine->withdraw(dollars(200)));
    sign_in();
    acceptor.put(3);
    show("deposit", machine->deposit());
    show("cancel", machine->cancel());  // the 3 notes in escrow come back
    show_bank(bank, card);
    std::cout << "notes: " << acceptor.in_store() << " in the store, " << acceptor.given_back() << " given back\n";
    // [/snippet:demo]
}
