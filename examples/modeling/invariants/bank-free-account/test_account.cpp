// MOD-06 tests: every operation, allowed or refused, leaves the invariants
// true; refusals change nothing.
#include "account.hpp"

#include <lld_test.hpp>

#include <cstdint>
#include <stdexcept>

using namespace lld::invariants;

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure if
// the condition is false. LLD_CHECK_EQ(actual, expected) records a failure
// unless the two are equal, and prints both. LLD_CHECK_THROWS(expression,
// type) fails unless the expression throws that type of exception. They come
// from the site's small test header, lld_test.hpp.

// namespace { ... } with no name keeps the helper private to this file.
namespace {

// A test account with a daily limit of 10'000 cents and one deposit of
// `cents` on day 1. deposit is [[nodiscard]]; static_cast<void> says the
// Outcome is ignored on purpose. The account is returned by value (moved
// or built in place), so each test gets its own.
Account funded(std::int64_t cents) {
    Account account{"Test", 10'000};
    static_cast<void>(account.deposit(1, cents));
    return account;
}

}  // namespace

LLD_TEST(a_new_account_is_open_empty_and_valid) {
    const Account account{"Test", 10'000};
    LLD_CHECK(account.is_open());
    LLD_CHECK_EQ(account.balance_cents(), std::int64_t{0});
    LLD_CHECK(account.invariants_hold());
}

// A limit of 0 would refuse every withdrawal, so no such account is made.
LLD_TEST(the_constructor_rejects_a_useless_limit) {
    LLD_CHECK_THROWS(Account("Test", 0), std::invalid_argument);
}

// Invariant 2 at its edge: one cent more than the balance is refused, and
// leaves the balance and the one-entry history as they were; exactly the
// balance is allowed.
LLD_TEST(no_overdraft_and_the_refusal_changes_nothing) {
    Account account = funded(5'000);
    LLD_CHECK(account.withdraw(2, 5'001) == Outcome::insufficient_funds);
    LLD_CHECK_EQ(account.balance_cents(), std::int64_t{5'000});
    LLD_CHECK_EQ(account.history().size(), std::size_t{1});
    LLD_CHECK(account.withdraw(2, 5'000) == Outcome::done);  // exactly all of it
    LLD_CHECK(account.invariants_hold());
}

// Invariant 4 at its edge: 6'000 + 4'000 reaches the 10'000 limit exactly,
// so even 1 more cent that day is refused (history stays at 3 entries:
// the deposit and two withdrawals). On day 3 the count starts again.
LLD_TEST(the_daily_limit_counts_every_withdrawal_that_day) {
    Account account = funded(50'000);
    LLD_CHECK(account.withdraw(2, 6'000) == Outcome::done);
    LLD_CHECK(account.withdraw(2, 4'000) == Outcome::done);  // 10'000: at the limit
    LLD_CHECK(account.withdraw(2, 1) == Outcome::over_daily_limit);
    LLD_CHECK_EQ(account.balance_cents(), std::int64_t{40'000});
    LLD_CHECK_EQ(account.history().size(), std::size_t{3});
    LLD_CHECK(account.withdraw(3, 10'000) == Outcome::done);  // a new day
    LLD_CHECK(account.invariants_hold());
}

// Caller mistakes throw: a zero amount, a negative amount, and day 0,
// which is earlier than the deposit on day 1. Each is wrapped in
// static_cast<void> because the function is [[nodiscard]]. The history
// still holds only the deposit.
//
// The last test checks the lifecycle: closing with money is refused and
// leaves the account open; after withdrawing everything it closes; then a
// deposit and a second close are refused, and the history keeps just the
// deposit and the withdrawal.
LLD_TEST(bad_arguments_are_rejected_before_anything_changes) {
    Account account = funded(5'000);
    LLD_CHECK_THROWS(static_cast<void>(account.deposit(2, 0)), std::invalid_argument);
    LLD_CHECK_THROWS(static_cast<void>(account.withdraw(2, -10)), std::invalid_argument);
    LLD_CHECK_THROWS(static_cast<void>(account.deposit(0, 100)), std::invalid_argument);
    LLD_CHECK_EQ(account.history().size(), std::size_t{1});
    LLD_CHECK(account.invariants_hold());
}

LLD_TEST(only_an_empty_account_closes_and_then_records_nothing) {
    Account account = funded(100);
    LLD_CHECK(account.close() == Outcome::still_has_money);
    LLD_CHECK(account.is_open());
    LLD_CHECK_EQ(account.balance_cents(), std::int64_t{100});
    LLD_CHECK(account.withdraw(2, 100) == Outcome::done);
    LLD_CHECK(account.close() == Outcome::done);
    LLD_CHECK(account.deposit(3, 100) == Outcome::account_closed);
    LLD_CHECK(account.close() == Outcome::account_closed);
    LLD_CHECK_EQ(account.history().size(), std::size_t{2});
    LLD_CHECK(account.invariants_hold());
}
// [/snippet:tests]
