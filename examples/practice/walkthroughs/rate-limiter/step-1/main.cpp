// PRC-10 step 1 demo: one limit for every client, a burst of 3 and then 2
// tokens a second, and room to track 2 clients. The clock is a ManualClock,
// so the output is the same on every run.

#include <chrono>
#include <iostream>
#include <string>

#include "clock.hpp"
#include "limiter.hpp"

using namespace std::chrono_literals;
using ratelimit::Decision;

namespace {

// Prints one request and what the limiter decided, for example
// "t=500ms  alice  allowed, 0 left".
void request(ratelimit::RateLimiter& limiter, const ratelimit::ManualClock& clock,
             const std::string& key) {
    const Decision decision = limiter.try_acquire(key);
    std::cout << "t=" << ratelimit::now_ms(clock) << "ms  " << key << "  "
              << ratelimit::to_string(decision.verdict);
    if (decision.allowed()) {
        std::cout << ", " << decision.remaining << " left\n";
    } else {
        std::cout << ", retry after " << decision.retry_after.count() << "ms\n";
    }
}

}  // namespace

int main() {
    ratelimit::ManualClock clock;
    ratelimit::RateLimiter limiter({.capacity = 3, .tokens_per_second = 2}, 2, clock);
    std::cout << "burst 3, then 2 tokens a second; at most 2 clients tracked\n";

    for (int i = 0; i < 4; ++i) request(limiter, clock, "alice");  // the 4th is refused
    clock.advance(499ms);
    request(limiter, clock, "alice");  // one millisecond too early
    clock.advance(1ms);
    request(limiter, clock, "alice");  // 500 ms at 2 a second is exactly one token

    request(limiter, clock, "bob");
    request(limiter, clock, "carol");  // both buckets still refilling: no room
    clock.advance(500ms);
    request(limiter, clock, "carol");  // bob's bucket is full again and is dropped
    std::cout << "tracked clients: " << limiter.tracked_clients() << '\n';

    // Fractions: 250 ms at 2 a second is half a token. The refused request
    // keeps that half, so 250 ms later the two halves make a whole token.
    request(limiter, clock, "alice");  // 1 token earned since t=500ms
    clock.advance(250ms);
    request(limiter, clock, "alice");  // half a token: refused
    clock.advance(250ms);
    request(limiter, clock, "alice");  // the second half completes it
    std::cout << "alice has " << limiter.tokens("alice").value_or(-1) << " tokens\n";
}
