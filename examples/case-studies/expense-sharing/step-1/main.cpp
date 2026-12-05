// CS-09 step 1 demo: a weekend away. Four expenses split three ways, two
// refused, the balances, and the transfers that settle up.

#include <iostream>
#include <string>
#include <variant>

#include "group.hpp"

using namespace expenses;

namespace {

// Adds the expense and prints its shares, or why it was refused.
void add(Group& group, const Expense& expense) {
    const SplitResult result = group.add_expense(expense);
    std::cout << expense.description << " (" << to_string(expense.amount) << ", paid by "
              << expense.paid_by << "): ";
    if (const auto* rejection = std::get_if<Rejection>(&result)) {
        std::cout << "refused, " << to_string(rejection->reason) << ". " << rejection->detail << "\n";
        return;
    }
    const char* separator = "";
    for (const Share& share : std::get<Shares>(result)) {
        std::cout << separator << share.member << " " << to_string(share.amount);
        separator = ", ";
    }
    std::cout << "\n";
}

void show(const Group& group) {
    std::cout << "Balances:";
    for (const auto& [member, balance] : group.balances()) {
        std::cout << " " << member << " " << to_string(balance);
    }
    std::cout << " (sum " << to_string(sum_of(group.balances())) << ")\n";
}

}  // namespace

int main() {
    // [snippet:demo]
    Group trip({"Asha", "Ben", "Chen", "Dana"});

    add(trip, {"Dinner", "Asha", units(100), Equal{{"Asha", "Ben", "Chen", "Dana"}}});
    // 10.00 / 3 leaves one cent over; Asha is listed first, so Asha pays it.
    add(trip, {"Taxi", "Ben", units(10), Equal{{"Asha", "Ben", "Chen"}}});
    add(trip, {"Hotel", "Chen", units(300),
               Exact{{{"Asha", units(100)}, {"Ben", units(100)}, {"Chen", units(50)},
                      {"Dana", units(50)}}}});
    // 25% of 45.67 is 11.4175: Ben and Dana lose more by rounding down
    // than Asha does, so the two spare cents go to them.
    add(trip, {"Groceries", "Dana", cents(4567), Percent{{{"Asha", 50}, {"Ben", 25}, {"Dana", 25}}}});

    add(trip, {"Museum", "Asha", units(40), Exact{{{"Asha", units(20)}, {"Ben", units(15)}}}});
    add(trip, {"Boat", "Eve", units(60), Equal{{"Asha", "Eve"}}});
    show(trip);

    std::cout << "Settle up:\n";
    for (const Transfer& transfer : settle_up(trip.balances())) {
        std::cout << "  " << transfer.from << " pays " << transfer.to << " "
                  << to_string(transfer.amount) << "\n";
        static_cast<void>(trip.record_transfer(transfer));  // accepted: it came from the plan
    }
    show(trip);
    // [/snippet:demo]
}
