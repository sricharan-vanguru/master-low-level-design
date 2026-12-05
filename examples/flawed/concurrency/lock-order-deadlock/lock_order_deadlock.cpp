// FLAWED: compiled so the page shows code that really builds, but never
// run as a test, because it can hang. Two transfers in opposite
// directions lock the same two mutexes in opposite orders.
//
// With no arguments, the two directions run one after the other, which
// cannot hang but lets ThreadSanitizer see both orders. With
// --together, they run at the same time, and the program usually hangs.
#include <cstdint>
#include <cstring>
#include <iostream>
#include <mutex>
#include <thread>

struct Account {
    std::mutex mutex;
    std::int64_t balance_cents = 0;
};

// [snippet:flawed-transfer]
bool transfer(Account& from, Account& to, std::int64_t cents) {  // FLAWED
    const std::scoped_lock lock_from(from.mutex);  // first the source...
    const std::scoped_lock lock_to(to.mutex);      // ...then the target
    // The two lines above are where it goes wrong. Each takes one mutex,
    // and the thread keeps holding the first while it waits for the second
    // ("hold and wait"). The order is "whatever the caller passed":
    // transfer(first, second, ...) locks first, then second, while
    // transfer(second, first, ...) locks second, then first. If those two
    // calls run at once and each thread gets its first lock, each then
    // waits forever for the mutex the other holds: a deadlock. Nothing
    // crashes and nothing is reported; both threads simply stop here.
    //
    // Everything below is correct on its own. Moves `cents` from `from` to
    // `to` and returns true, or returns false and changes nothing if
    // `from` holds too little. Both locks are released when the function
    // returns, lock_to first, then lock_from.
    if (from.balance_cents < cents) {
        return false;
    }
    from.balance_cents -= cents;
    to.balance_cents += cents;
    return true;
}
// [/snippet:flawed-transfer]

int main(int argc, char** argv) {
    const bool together = argc > 1 && std::strcmp(argv[1], "--together") == 0;
    Account a;
    Account b;
    a.balance_cents = 100'00;
    b.balance_cents = 100'00;

    auto forward = [&] {
        for (int i = 0; i < 100'000; ++i) {
            transfer(a, b, 1);
        }
    };
    auto backward = [&] {
        for (int i = 0; i < 100'000; ++i) {
            transfer(b, a, 1);
        }
    };
    if (together) {
        std::jthread one(forward);
        std::jthread two(backward);
    } else {
        std::jthread(forward).join();
        std::jthread(backward).join();
    }
    std::cout << "finished: " << a.balance_cents << ' ' << b.balance_cents << '\n';
}
