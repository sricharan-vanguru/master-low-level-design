// MOD-06 example: an account's rules hold whatever the caller asks.
//
// Ownership: main owns the account. Thread safety: single-threaded.
#include "account.hpp"

#include <iostream>
#include <string_view>

using namespace lld::invariants;

namespace {

std::string_view text(Outcome outcome) {
    switch (outcome) {
        case Outcome::done: return "done";
        case Outcome::account_closed: return "refused: account closed";
        case Outcome::insufficient_funds: return "refused: not enough money";
        case Outcome::over_daily_limit: return "refused: over the daily limit";
        case Outcome::still_has_money: return "refused: withdraw the balance first";
    }
    return "unknown";
}

}  // namespace

int main() {
    // [snippet:usage]
    // Amounts are in cents: 20'000 is $200.00. text() (above main) turns an
    // Outcome into words. Balance after each line, if it changes: 30'000,
    // then 15'000, then (day 3) 0. The second withdrawal on day 2 is refused
    // because the day's total would be 150 + 100 = 250 dollars, over the
    // limit. On day 3, 200.00 is within the limit, but only 150.00 is left.
    Account account{"Sam Lee", 20'000};  // daily withdrawal limit: $200.00
    std::cout << "deposit 300.00 on day 1: " << text(account.deposit(1, 30'000)) << '\n';
    std::cout << "withdraw 150.00 on day 2: " << text(account.withdraw(2, 15'000)) << '\n';
    std::cout << "withdraw 100.00 on day 2: " << text(account.withdraw(2, 10'000)) << '\n';
    std::cout << "withdraw 200.00 on day 3: " << text(account.withdraw(3, 20'000)) << '\n';
    std::cout << "close: " << text(account.close()) << '\n';
    std::cout << "withdraw 150.00 on day 3: " << text(account.withdraw(3, 15'000)) << '\n';
    std::cout << "close: " << text(account.close()) << '\n';
    // The account is closed now, so the deposit is refused.
    std::cout << "deposit 10.00 on day 4: " << text(account.deposit(4, 1'000)) << '\n';
    std::cout << "balance " << account.balance_cents() << " cents, "
              << account.history().size() << " transactions\n";
    // [/snippet:usage]
}
