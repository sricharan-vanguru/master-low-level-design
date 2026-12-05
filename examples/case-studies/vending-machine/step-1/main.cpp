// An afternoon at one machine: change that largest-first would miss, a
// short credit, a cancel, a sale refused for want of change, a jam, and
// the operator's visit.
#include "coins.hpp"
#include "dispenser.hpp"
#include "machine.hpp"

#include <iostream>
#include <set>
#include <string>

using namespace vending;

namespace {

// Stands in for the motors. Jams on the slots in `jams`.
class DemoDispenser final : public Dispenser {
public:
    bool release(const std::string& slot) override { return jams.count(slot) == 0; }
    std::set<std::string> jams;
};

std::string describe(SaleStatus status) {
    switch (status) {
        case SaleStatus::sold:
            return "sold";
        case SaleStatus::no_credit:
            return "insert coins first";
        case SaleStatus::not_enough_credit:
            return "not enough credit";
        case SaleStatus::unknown_slot:
            return "no such slot";
        case SaleStatus::sold_out:
            return "sold out";
        case SaleStatus::out_of_order:
            return "out of order";
        case SaleStatus::no_change:
            return "cannot give change, choose another or cancel";
        case SaleStatus::jammed:
            return "item stuck, not charged";
        case SaleStatus::unavailable:
            return "machine in service";
    }
    return "?";
}

void insert(VendingMachine& m, Coin coin) {
    const bool accepted = m.insert(coin);
    std::cout << "Insert " << format_cents(value_cents(coin)) << " -> "
              << (accepted ? m.display() : "refused") << '\n';
}

void choose(VendingMachine& m, const std::string& code) {
    const SaleResult r = m.choose(code);
    std::cout << "Choose " << code << " (" << format_cents(r.price_cents) << ") -> "
              << describe(r.status);
    if (r.status == SaleStatus::sold) {
        std::cout << ": " << m.slot(code).product << ", change " << vending::describe(r.change);
    }
    std::cout << " | " << m.display() << '\n';
}

void cancel(VendingMachine& m) {
    std::cout << "Cancel -> returns " << vending::describe(m.cancel()) << " | " << m.display()
              << '\n';
}

void box(const VendingMachine& m) {
    std::cout << "  coin box: " << vending::describe(m.coin_box()) << '\n';
}

}  // namespace

// [snippet:demo]
// insert, choose, cancel, and box are small helpers above main (not shown)
// that call the machine and print one line each: what was done, the result,
// and the display. DemoDispenser is a stand-in for the motors that reports
// "dropped" for every slot except those in its `jams` set.
int main() {
    // motors is created first, so it outlives m (locals are destroyed in
    // reverse order). The machine keeps only a reference to it.
    DemoDispenser motors;
    // A new machine has three empty slots and starts with the door open
    // (Maintenance), so the operator can stock it.
    VendingMachine m({"A1", "A2", "B1"}, motors);
    // stock(slot, product, price in cents, count): water costs 1.00.
    m.stock("A1", "Water", 100, 2);
    m.stock("A2", "Juice", 150, 1);
    m.stock("B1", "Crisps", 140, 3);
    // A "float" is the coins put in a till at the start so change can be
    // paid: here one 0.50 and three 0.20.
    Coins float_coins;
    float_coins.add(Coin::c50, 1);
    float_coins.add(Coin::c20, 3);
    m.load_coins(float_coins);
    m.close_door();  // Maintenance to Idle: customers can now buy
    std::cout << "Display: " << m.display() << '\n';
    box(m);

    std::cout << "-- 0.60 change from 1 x 0.50 + 3 x 0.20\n";
    insert(m, Coin::c200);
    choose(m, "B1");
    box(m);

    std::cout << "-- short credit, then the last juice\n";
    insert(m, Coin::c100);
    choose(m, "A2");
    insert(m, Coin::c50);
    choose(m, "A2");

    std::cout << "-- changed their mind\n";
    insert(m, Coin::c50);
    insert(m, Coin::c20);
    cancel(m);

    std::cout << "-- no coins for 0.60 now\n";
    box(m);
    insert(m, Coin::c200);
    choose(m, "B1");
    std::cout << "Operator opens door -> " << (m.open_door() ? "open" : "refused, credit pending")
              << '\n';
    choose(m, "A1");

    std::cout << "-- a jam\n";
    motors.jams.insert("A1");  // from now on the stand-in reports A1 as jammed
    insert(m, Coin::c50);
    insert(m, Coin::c50);
    choose(m, "A1");
    choose(m, "A1");
    choose(m, "A2");
    cancel(m);

    std::cout << "-- the operator's visit\n";
    motors.jams.clear();  // the operator frees the stuck item
    std::cout << "Operator opens door -> " << (m.open_door() ? "open" : "refused") << " | "
              << m.display() << '\n';
    insert(m, Coin::c100);  // refused: the door is open
    m.stock("A1", "Water", 100, 6);  // restocking also clears A1's jam flag
    m.stock("A2", "Juice", 150, 4);
    // The operator empties the 2.00 coins and adds small ones for change.
    Coins takings;
    takings.add(Coin::c200, 2);
    std::cout << "Takes " << vending::describe(m.take_coins(takings)) << '\n';
    Coins small;
    small.add(Coin::c20, 5);
    small.add(Coin::c10, 5);
    m.load_coins(small);
    m.close_door();
    box(m);
    insert(m, Coin::c200);
    choose(m, "B1");
}
// [/snippet:demo]
