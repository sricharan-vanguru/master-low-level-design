// CS-16 step 2 demo: the step 1 story with the two changes: a parcel put
// in a larger compartment when its size is full, and listeners that are
// told about deposits, pickups, and expiries.

#include <chrono>
#include <iostream>
#include <stdexcept>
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

// Sends the code to the recipient. Here "sending" is printing; a real
// one would hand the message to an SMS or e-mail service.
class TextMessages final : public LockerListener {
public:
    void on_deposited(const Deposited& e) override {
        std::cout << "  [sms to " << e.recipient << "] your parcel is in compartment " << e.compartment
                  << ", code " << e.code << ", until " << since_start(e.expires_at) << '\n';
    }
    void on_expired(const Expired& e) override {
        std::cout << "  [sms to " << e.recipient << "] your parcel was not collected in time"
                  << " and will be sent back\n";
    }
};

// A record for staff. It never writes the code down.
class AuditLog final : public LockerListener {
public:
    void on_deposited(const Deposited& e) override {
        std::cout << "  [log] parcel " << e.parcel.value << " in " << e.compartment
                  << (e.upgraded ? " (larger than needed)" : "") << '\n';
    }
    void on_picked_up(const PickedUp& e) override {
        std::cout << "  [log] parcel " << e.parcel.value << " picked up from " << e.compartment << '\n';
    }
    void on_expired(const Expired& e) override {
        std::cout << "  [log] parcel " << e.parcel.value << " expired in " << e.compartment << '\n';
    }
};

// A listener with a bug: it throws on every pickup.
class BrokenScreen final : public LockerListener {
public:
    void on_picked_up(const PickedUp&) override { throw std::runtime_error("screen offline"); }
};

// Deposits a parcel and prints what happened.
void drop_off(CourierAccess& courier, const std::string& recipient, Size size) {
    std::cout << "deposit " << to_string(size) << " for " << recipient << '\n';
    const DepositResult result = courier.deposit(ParcelInfo{recipient, size});
    // std::get_if gives a pointer to the refusal if that is what the
    // variant holds, and nullptr if it holds a Receipt.
    if (const auto* refusal = std::get_if<DepositRefusal>(&result)) {
        std::cout << "  refused (" << to_string(*refusal) << ")\n";
    }
}

// Tries a code and prints both what the bank knows and what the screen shows.
void try_code(CustomerAccess& customer, const std::string& who, const std::string& code) {
    std::cout << who << " enters " << code << '\n';  // first, so listener output comes after
    const PickupResult result = customer.pick_up(code);
    if (const auto* opened = std::get_if<Opened>(&result)) {
        std::cout << "  compartment " << opened->compartment << " opens\n";
        return;
    }
    const PickupRefusal refusal = std::get<PickupRefusal>(result);
    std::cout << "  refused, log says \"" << to_string(refusal) << "\", screen says \""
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
    // The clock, code source, and listeners are made first so they outlive
    // the bank, which keeps pointers to them.
    ManualClock clock{start};
    ScriptedCodes codes{{"482913", "730154", "119806", "604327", "258461"}};
    TextMessages texts;
    AuditLog log;
    BrokenScreen screen;
    LockerBank bank({Size::small, Size::small, Size::medium, Size::large}, 48h, clock, codes);
    bank.add_listener(texts);
    bank.add_listener(log);
    bank.add_listener(screen);
    CourierAccess courier{bank};
    CustomerAccess customer{bank};

    drop_off(courier, "alice", Size::small);
    drop_off(courier, "bob", Size::small);
    drop_off(courier, "carol", Size::small);  // small ones taken: goes in the medium one
    drop_off(courier, "dave", Size::small);   // medium taken too: goes in the large one
    drop_off(courier, "erin", Size::large);   // the cost: no room left for a large parcel
    show(bank);

    clock.advance(2h);
    try_code(customer, "alice", "482913");
    try_code(customer, "alice", "482913");  // the same code a second time
    std::cout << "listener failures: " << bank.listener_failures() << '\n';
    bank.remove_listener(screen);  // the broken screen is taken off the list

    clock.advance(46h);  // now exactly 48 hours after the deposits
    try_code(customer, "bob", "730154");

    const std::vector<Opened> collected = courier.collect_expired();
    std::cout << "courier collects:";
    for (const Opened& o : collected) std::cout << " compartment " << o.compartment;
    std::cout << '\n';
    show(bank);
    // No need to remove texts and log: the bank was declared after them,
    // so it is destroyed first and never calls a destroyed listener.
}
