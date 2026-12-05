// CS-16 step 1 demo: deposits, a refusal when a size is full, a pickup,
// a reused code, a wrong code, a code that expires, and a courier
// collecting what was not picked up.

#include <chrono>
#include <iostream>
#include <string>
#include <variant>
#include <vector>

#include "locker_bank.hpp"

using namespace locker;
using namespace std::chrono;

namespace {

const TimePoint start = sys_days{2026y / 3 / 2} + 9h;

// Times are shown as hours and minutes since the demo began.
std::string since_start(TimePoint t) {
    const auto passed = duration_cast<minutes>(t - start);
    return "+" + std::to_string(passed.count() / 60) + "h" + std::to_string(passed.count() % 60) + "m";
}

// Deposits a parcel and prints what happened. Returns the code, or "" if
// the deposit was refused.
std::string drop_off(CourierAccess& courier, const std::string& recipient, Size size) {
    const DepositResult result = courier.deposit(ParcelInfo{recipient, size});
    std::cout << "deposit " << to_string(size) << " for " << recipient << ": ";
    // std::get_if gives a pointer to the Receipt if that is what the
    // variant holds, and nullptr if it holds a refusal.
    if (const auto* receipt = std::get_if<Receipt>(&result)) {
        std::cout << "compartment " << receipt->compartment << ", code " << receipt->code
                  << ", until " << since_start(receipt->expires_at) << '\n';
        return receipt->code;
    }
    std::cout << "refused (" << to_string(std::get<DepositRefusal>(result)) << ")\n";
    return "";
}

// Tries a code and prints both what the bank knows and what the screen shows.
void try_code(CustomerAccess& customer, const std::string& who, const std::string& code) {
    const PickupResult result = customer.pick_up(code);
    std::cout << who << " enters " << code << ": ";
    if (const auto* opened = std::get_if<Opened>(&result)) {
        std::cout << "compartment " << opened->compartment << " opens\n";
        return;
    }
    const PickupRefusal refusal = std::get<PickupRefusal>(result);
    std::cout << "refused, log says \"" << to_string(refusal) << "\", screen says \""
              << customer_message(refusal) << "\"\n";
}

void show(const LockerBank& bank) {
    for (const Compartment& c : bank.compartments()) {
        std::cout << "  " << c.number() << " " << to_string(c.size()) << ": " << to_string(c.state());
        if (const auto id = c.parcel()) {
            const Parcel& p = bank.parcel(*id);
            std::cout << " (" << p.info().recipient << ", " << to_string(p.state()) << ")";
        }
        std::cout << '\n';
    }
}

}  // namespace

int main() {
    // The clock and code source are made first so they outlive the bank,
    // which keeps pointers to them.
    ManualClock clock{start};
    ScriptedCodes codes{{"482913", "730154", "119806", "604327", "258461"}};
    LockerBank bank({Size::small, Size::small, Size::medium, Size::large}, 48h, clock, codes);
    CourierAccess courier{bank};
    CustomerAccess customer{bank};

    const std::string alice = drop_off(courier, "alice", Size::small);
    const std::string bob = drop_off(courier, "bob", Size::small);
    drop_off(courier, "carol", Size::small);  // both small ones are taken
    drop_off(courier, "dave", Size::large);
    show(bank);

    clock.advance(2h);
    try_code(customer, "alice", alice);
    try_code(customer, "alice", alice);  // the same code a second time
    try_code(customer, "someone", "000000");

    clock.advance(46h);  // now exactly 48 hours after bob's deposit
    try_code(customer, "bob", bob);
    show(bank);

    const std::vector<Opened> collected = courier.collect_expired();
    std::cout << "courier collects:";
    for (const Opened& o : collected) std::cout << " compartment " << o.compartment;
    std::cout << '\n';

    std::cout << "close compartment 1: " << (courier.take_out_of_service(1) ? "done" : "refused") << '\n';
    drop_off(courier, "carol", Size::small);
    show(bank);
}
