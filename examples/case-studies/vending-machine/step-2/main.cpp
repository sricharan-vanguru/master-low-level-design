// The same machine with a card reader: a card sale, a declined card, a
// coin pushed in during a card sale, a jam that cancels the reservation,
// and a coin sale as before.
#include "card_payments.hpp"
#include "coins.hpp"
#include "dispenser.hpp"
#include "machine.hpp"

#include <iostream>
#include <optional>
#include <set>
#include <string>

using namespace vending;

namespace {

class DemoDispenser final : public Dispenser {
public:
    bool release(const std::string& slot) override {
        const bool dropped = jams.count(slot) == 0;
        std::cout << "  motor " << slot << (dropped ? ": dropped" : ": jammed") << '\n';
        return dropped;
    }
    std::set<std::string> jams;
};

// Stands in for the card provider. Declines the token "declined".
class DemoCards final : public CardPayments {
public:
    std::optional<AuthorizationId> authorize(const std::string& token,
                                             std::int64_t cents) override {
        if (token == "declined") {
            std::cout << "  provider: declined\n";
            return std::nullopt;
        }
        ++last_;
        std::cout << "  provider: reserved " << format_cents(cents) << " as #" << last_ << '\n';
        return AuthorizationId{last_};
    }
    void capture(AuthorizationId id) noexcept override {
        std::cout << "  provider: captured #" << id.value << '\n';
    }
    void cancel(AuthorizationId id) noexcept override {
        std::cout << "  provider: cancelled #" << id.value << '\n';
    }

private:
    std::uint64_t last_ = 0;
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
        case SaleStatus::present_card:
            return "present card";
        case SaleStatus::declined:
            return "card declined";
        case SaleStatus::coins_inserted:
            return "pay with your coins or cancel first";
        case SaleStatus::no_card_sale:
            return "choose a product first";
    }
    return "?";
}

void report(const std::string& action, const SaleResult& r, const VendingMachine& m) {
    std::cout << action << " -> " << describe(r.status);
    if (r.status == SaleStatus::sold && !r.change.empty()) {
        std::cout << ", change " << vending::describe(r.change);
    }
    std::cout << " | " << m.display() << '\n';
}

}  // namespace

// [snippet:demo]
int main() {
    DemoDispenser motors;
    DemoCards cards;
    VendingMachine m({"A1", "A2", "B1"}, motors, cards);
    m.stock("A1", "Water", 100, 2);
    m.stock("A2", "Juice", 150, 1);
    m.stock("B1", "Crisps", 140, 3);
    Coins float_coins;
    float_coins.add(Coin::c50, 1);
    float_coins.add(Coin::c20, 3);
    m.load_coins(float_coins);
    m.close_door();

    std::cout << "-- card sale\n";
    report("Card for A2", m.choose_card("A2"), m);
    report("Present card", m.present_card("card-1"), m);

    std::cout << "-- declined\n";
    report("Card for A1", m.choose_card("A1"), m);
    report("Present card", m.present_card("declined"), m);

    std::cout << "-- a coin during a card sale\n";
    report("Card for B1", m.choose_card("B1"), m);
    std::cout << "Insert 1.00 -> " << (m.insert(Coin::c100) ? "accepted" : "refused") << '\n';
    std::cout << "Operator opens door -> " << (m.open_door() ? "open" : "refused, sale in progress")
              << '\n';
    std::cout << "Cancel -> returns " << vending::describe(m.cancel()) << " | " << m.display()
              << '\n';

    std::cout << "-- a jam\n";
    motors.jams.insert("A1");
    report("Card for A1", m.choose_card("A1"), m);
    report("Present card", m.present_card("card-2"), m);
    report("Card for A1", m.choose_card("A1"), m);

    std::cout << "-- coins, as before\n";
    m.insert(Coin::c200);
    report("Card for B1 with 2.00 inside", m.choose_card("B1"), m);
    report("Choose B1", m.choose("B1"), m);
}
// [/snippet:demo]
