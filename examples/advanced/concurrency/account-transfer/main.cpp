#include "bank.hpp"

#include <cstdint>
#include <iostream>
#include <thread>
#include <vector>

// [snippet:main]
int main() {
    // Amounts are in cents. The ' in 100'00 only separates digits (C++14),
    // so 100'00 is 10000 cents, written to read as 100.00.
    bank::Bank bank({100'00, 100'00, 100'00});  // three accounts, 100.00 each

    // Two threads move money in opposite directions between the same two
    // accounts at the same time: the pattern that deadlocks the flawed
    // version.
    // Each lambda captures `bank` by reference: both threads share the one
    // Bank, which lives in main() and outlives them.
    {
        std::jthread forward([&bank] {
            for (int i = 0; i < 10'000; ++i) {
                bank.transfer(0, 1, 1);
            }
        });
        std::jthread backward([&bank] {
            for (int i = 0; i < 10'000; ++i) {
                bank.transfer(1, 0, 1);
            }
        });
    }  // both joined: each std::jthread waits for its thread when destroyed
    // Each direction moved one cent 10,000 times, so accounts 0 and 1 are
    // back at 10000 cents each.
    std::cout << "after 20000 opposite transfers: " << bank.balance(0) << ' '
              << bank.balance(1) << " cents\n";

    // Account 2 holds 10000 cents (100.00), less than the 15000 asked for,
    // so this is refused: transfer() returns false and changes nothing.
    const bool moved = bank.transfer(2, 0, 150'00);
    std::cout << "transfer of 150.00 from account 2: " << (moved ? "done" : "refused") << '\n';

    // Account 2 took part in no transfer, so its statement has no entries.
    const bank::Statement statement = bank.statement(2);
    std::cout << "account 2: opened with " << statement.opening_cents << ", holds "
              << statement.balance_cents << ", " << statement.entries.size() << " transfers\n";
    std::cout << "transfers recorded: " << bank.transfer_count() << '\n';
}
// [/snippet:main]
