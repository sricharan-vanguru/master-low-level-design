#include "bank.hpp"

#include <lld_test.hpp>

#include <atomic>
#include <cstdint>
#include <latch>
#include <random>
#include <stdexcept>
#include <thread>
#include <vector>

using namespace bank;

// The test harness is not thread safe, so the threads in these tests
// only record what they saw; every LLD_CHECK runs on the main thread
// after the other threads have joined.

LLD_TEST(a_transfer_moves_money_or_changes_nothing) {
    Bank bank({50'00, 10'00});
    LLD_CHECK(bank.transfer(0, 1, 20'00));
    LLD_CHECK_EQ(bank.balance(0), 30'00);
    LLD_CHECK_EQ(bank.balance(1), 30'00);

    LLD_CHECK(!bank.transfer(1, 0, 30'01));  // too little money: refused
    LLD_CHECK_EQ(bank.balance(0), 30'00);
    LLD_CHECK_EQ(bank.balance(1), 30'00);
    LLD_CHECK_EQ(bank.transfer_count(), 1u);
}

LLD_TEST(bad_requests_are_rejected_before_any_lock) {
    Bank bank({50'00, 10'00});
    LLD_CHECK_THROWS(bank.transfer(0, 0, 1), std::invalid_argument);  // would lock one mutex twice
    LLD_CHECK_THROWS(bank.transfer(0, 1, 0), std::invalid_argument);
    LLD_CHECK_THROWS(bank.transfer(0, 7, 1), std::invalid_argument);
    LLD_CHECK_EQ(bank.transfer_count(), 0u);
}

// [snippet:concurrent-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) records one
// if the two values are not equal, and prints both. They come from the
// site's small test header, lld_test.hpp, and must run on the main thread.

// Sets up five accounts and 8 threads ("clerks") that each try 5,000
// random transfers among them, in every direction at once. Proves that
// money is conserved, that no balance went below zero, and that the
// ledger holds exactly the transfers that succeeded. Finishing at all
// shows that this run did not deadlock.
LLD_TEST(money_is_neither_made_nor_lost_by_concurrent_transfers) {
    // 100.00 + 200.00 + 50.00 + 0 + 75.00 = 425.00 in total.
    const std::vector<std::int64_t> opening{100'00, 200'00, 50'00, 0, 75'00};
    Bank bank(opening);
    std::atomic<std::size_t> done{0};  // successful transfers, from every clerk
    {
        std::vector<std::jthread> clerks;
        for (unsigned seed = 1; seed <= 8; ++seed) {
            clerks.emplace_back([&bank, &done, seed] {
                // A seeded generator gives the same "random" numbers on
                // every run, so a failure can be repeated. A std::mt19937
                // is not thread safe, so each thread has its own.
                std::mt19937 random(seed);  // each thread its own generator
                std::uniform_int_distribution<AccountId> account(0, 4);  // 0 to 4
                std::uniform_int_distribution<std::int64_t> amount(1, 40'00);  // up to 40.00
                for (int i = 0; i < 5000; ++i) {
                    const AccountId from = account(random);
                    // Adds 1 to 4 to `from`, wrapping round at 5, so `to`
                    // is any of the other four accounts but never `from`.
                    const AccountId to = (from + 1 + account(random) % 4) % 5;  // never from
                    // false (too little money) is an expected outcome here.
                    if (bank.transfer(from, to, amount(random))) {
                        done.fetch_add(1);
                    }
                }
            });
        }
    }  // joined: if two transfers deadlocked, this would never finish
    // Every clerk has finished, so the balances no longer change.
    std::int64_t total = 0;
    bool negative = false;
    for (AccountId id = 0; id < bank.account_count(); ++id) {
        total += bank.balance(id);
        negative = negative || bank.balance(id) < 0;
    }
    LLD_CHECK_EQ(total, 425'00);
    LLD_CHECK(!negative);
    LLD_CHECK_EQ(bank.transfer_count(), done.load());
}

// Sets up an auditor thread that takes statements of all three accounts,
// over and over, while three clerk threads transfer. Checks that every
// statement agrees with itself: its opening balance plus the money in,
// minus the money out, equals its balance.
LLD_TEST(every_statement_agrees_with_itself_while_transfers_run) {
    Bank bank({100'00, 100'00, 100'00});
    // Written by the auditor, read by the main thread after the join.
    std::atomic<int> disagreements{0};
    std::atomic<int> statements{0};
    // A one-time gate: wait() blocks until count_down() brings 1 to 0.
    std::latch auditor_started{1};
    {
        // The body takes a std::stop_token, so the auditor can be asked to
        // stop; [&] captures everything it uses by reference.
        std::jthread auditor([&](std::stop_token stop) {
            auditor_started.count_down();  // tells the main thread "running"
            // do ... while: at least one round of three statements, even
            // if the stop request comes early.
            do {
                for (AccountId id = 0; id < 3; ++id) {
                    const Statement s = bank.statement(id);
                    std::int64_t expected = s.opening_cents;
                    // Money in adds, money out subtracts: ?: picks the sign.
                    for (const Transfer& entry : s.entries) {
                        expected += (entry.to == id ? entry.cents : -entry.cents);
                    }
                    if (expected != s.balance_cents) {
                        disagreements.fetch_add(1);
                    }
                    statements.fetch_add(1);
                }
            } while (!stop.stop_requested());
        });
        auditor_started.wait();  // the clerks start only once the auditor runs
        std::vector<std::jthread> clerks;
        for (AccountId from = 0; from < 3; ++from) {
            clerks.emplace_back([&bank, from] {
                for (int i = 0; i < 3000; ++i) {
                    // Clerk `from` sends to the next account, then the one
                    // after (wrapping round at 3), never to itself, 1 to 5
                    // cents at a time. static_cast<void> says the result
                    // (moved or refused) is ignored on purpose.
                    static_cast<void>(bank.transfer(from, (from + 1 + i % 2) % 3, 1 + i % 5));
                }
            });
        }
        // The clerks were declared last, so they are joined first; then the
        // auditor is asked to stop and joined.
    }
    LLD_CHECK(statements.load() > 0);
    LLD_CHECK_EQ(disagreements.load(), 0);
}
// [/snippet:concurrent-tests]

// [snippet:listener-test]
// Sets up a bank whose listener calls back into the same bank. Proves
// that transfer() calls the listener with no lock held (otherwise the
// test hangs) and that the listener sees the transfer already finished.
LLD_TEST(the_listener_runs_after_the_locks_are_released) {
    // The listener must be written before the Bank exists, so it cannot
    // name `bank` yet. It captures this pointer by reference instead, and
    // the pointer is set to the bank just after the bank is made.
    const Bank* self = nullptr;
    std::vector<std::int64_t> seen;  // what the listener saw, in order
    // The listener runs on the thread that calls transfer(), here the
    // test's own thread, so `seen` needs no lock.
    Bank bank({10'00, 0}, [&self, &seen](const Transfer& done) {
        // Calling back into the bank locks an account mutex. If transfer()
        // still held it, this thread would wait for itself forever.
        seen.push_back(self->balance(done.to));
        seen.push_back(static_cast<std::int64_t>(self->transfer_count()));
    });
    self = &bank;

    LLD_CHECK(bank.transfer(0, 1, 4'00));  // 4.00 from account 0 to account 1
    LLD_CHECK_EQ(seen.size(), 2u);  // the listener ran exactly once
    LLD_CHECK_EQ(seen[0], 4'00);  // the listener sees the finished transfer
    LLD_CHECK_EQ(seen[1], 1);  // and the transfer was already in the ledger
}
// [/snippet:listener-test]
