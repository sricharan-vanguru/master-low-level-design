// CS-09 step 2 demo: the same weekend away, with a base currency (EUR)
// and fixed rates for USD and GBP. Expenses are converted once, then
// split; an unknown currency is refused.

#include <iostream>
#include <string>
#include <variant>

#include "group.hpp"

using namespace expenses;

namespace {

// Adds the expense and prints what it came to and its shares, or why it
// was refused.
void add(Group& group, const Expense& expense) {
    const SplitResult result = group.add_expense(expense);
    std::cout << expense.description << " (" << to_string(expense.amount) << " " << expense.currency
              << ", paid by " << expense.paid_by << "): ";
    if (const auto* rejection = std::get_if<Rejection>(&result)) {
        std::cout << "refused, " << to_string(rejection->reason) << ". " << rejection->detail << "\n";
        return;
    }
    const Accepted& accepted = std::get<Accepted>(result);
    std::cout << to_string(accepted.base_amount) << " " << group.base_currency() << " =";
    const char* separator = " ";
    for (const Share& share : accepted.shares) {
        std::cout << separator << share.member << " " << to_string(share.amount);
        separator = ", ";
    }
    std::cout << "\n";
}

void show(const Group& group) {
    std::cout << "Balances in " << group.base_currency() << ":";
    for (const auto& [member, balance] : group.balances()) {
        std::cout << " " << member << " " << to_string(balance);
    }
    std::cout << " (sum " << to_string(sum_of(group.balances())) << ")\n";
}

}  // namespace

int main() {
    // [snippet:demo]
    // 1 USD = 0.92 EUR and 1 GBP = 1.17 EUR, fixed for the whole trip.
    Group trip({"Asha", "Ben", "Chen", "Dana"},
               RateTable("EUR", {{"USD", 920'000}, {"GBP", 1'170'000}}));

    add(trip, {"Dinner", "Asha", units(100), "EUR", Equal{{"Asha", "Ben", "Chen", "Dana"}}});
    // 10.00 USD is 9.20 EUR; 920 / 3 leaves 2 cents, for Asha and Ben.
    add(trip, {"Taxi", "Ben", units(10), "USD", Equal{{"Asha", "Ben", "Chen"}}});
    // The parts are checked in GBP (they add up to 300.00), then used as
    // weights for the 351.00 EUR the hotel came to.
    add(trip, {"Hotel", "Chen", units(300), "GBP",
               Exact{{{"Asha", units(100)}, {"Ben", units(100)}, {"Chen", units(50)},
                      {"Dana", units(50)}}}});
    // 45.67 USD is 42.0164 EUR, rounded once to 42.02, then split.
    add(trip, {"Groceries", "Dana", cents(4567), "USD",
               Percent{{{"Asha", 50}, {"Ben", 25}, {"Dana", 25}}}});
    // 1.00 USD is 0.92 EUR, split three ways. Converting each USD share
    // (0.34, 0.33, 0.33) on its own would give 0.31 + 0.30 + 0.30 = 0.91.
    add(trip, {"Stamps", "Asha", units(1), "USD", Equal{{"Ben", "Chen", "Dana"}}});

    add(trip, {"Fondue", "Ben", units(80), "CHF", Equal{{"Asha", "Ben"}}});
    show(trip);

    std::cout << "Settle up in " << trip.base_currency() << ":\n";
    for (const Transfer& transfer : settle_up(trip.balances())) {
        std::cout << "  " << transfer.from << " pays " << transfer.to << " "
                  << to_string(transfer.amount) << "\n";
        static_cast<void>(trip.record_transfer(transfer));  // accepted: it came from the plan
    }
    show(trip);
    // [/snippet:demo]
}
