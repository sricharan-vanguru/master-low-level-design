// PRC-10 step 2 demo: two tiers, free (a burst of 5, then 1 token a second)
// and paid (a burst of 20, then 10 a second), and clients moved between
// them while they are making requests. The clock is a ManualClock, so the
// output is the same on every run.

#include <chrono>
#include <cstdint>
#include <iostream>
#include <optional>
#include <string>

#include "clock.hpp"
#include "limiter.hpp"

using namespace std::chrono_literals;
using ratelimit::Decision;

namespace {

// Makes `count` requests for `key` at the current time and prints a
// summary, for example "t=0ms  alice (free)  6 requests: 5 allowed, then
// no tokens, retry after 1000ms".
void requests(ratelimit::RateLimiter& limiter, const ratelimit::ManualClock& clock,
              const std::string& key, int count) {
    int allowed = 0;
    Decision last;
    for (int i = 0; i < count; ++i) {
        last = limiter.try_acquire(key);
        if (last.allowed()) ++allowed;
    }
    std::cout << "t=" << ratelimit::now_ms(clock) << "ms  " << key << " ("
              << limiter.tier_of(key) << ")  " << count << " requests: " << allowed << " allowed";
    if (last.allowed()) {
        std::cout << ", " << last.remaining << " left\n";
    } else {
        std::cout << ", then " << ratelimit::to_string(last.verdict) << ", retry after "
                  << last.retry_after.count() << "ms\n";
    }
}

// Moves `key` to `tier` and prints the bucket it is left with.
void change_tier(ratelimit::RateLimiter& limiter, const std::string& key,
                 const std::string& tier) {
    std::cout << "        " << key << " to " << tier << ": ";
    if (!limiter.set_tier(key, tier)) {
        std::cout << "refused, no such tier; still " << limiter.tier_of(key) << '\n';
        return;
    }
    // tokens() is nullopt for a client with no bucket yet.
    const std::optional<std::int64_t> left = limiter.tokens(key);
    if (left) {
        std::cout << "now " << *left << " tokens\n";
    } else {
        std::cout << "no bucket yet; the first request gets a full one\n";
    }
}

}  // namespace

int main() {
    ratelimit::ManualClock clock;
    ratelimit::RateLimiter limiter(
        {{"free", {.capacity = 5, .tokens_per_second = 1}},
         {"paid", {.capacity = 20, .tokens_per_second = 10}}},
        "free", 100, clock);
    std::cout << "free: burst 5, then 1 a second; paid: burst 20, then 10 a second\n";

    // An upgrade keeps what was used: 5 used of 20 leaves 15, not 20.
    requests(limiter, clock, "alice", 6);
    change_tier(limiter, "alice", "paid");
    requests(limiter, clock, "alice", 16);
    clock.advance(500ms);  // at the paid rate: 5 tokens
    requests(limiter, clock, "alice", 5);

    // A downgrade keeps what was used too: 17 used of 5 means 12 owed.
    change_tier(limiter, "bob", "paid");
    requests(limiter, clock, "bob", 17);
    change_tier(limiter, "bob", "free");
    requests(limiter, clock, "bob", 2);
    clock.advance(13s);  // 13 tokens at the free rate pay it back and one more
    requests(limiter, clock, "bob", 2);

    // Unknown tier names are refused and change nothing.
    change_tier(limiter, "carol", "gold");
}
