// Step 2: step 1 plus per-client tiers that can change at run time. The
// step 1 tests are kept, on a limiter with a single tier; sections 5 and 6
// are new. Tests are named after the acceptance criteria on the PRC-10
// page. Every
// test uses a ManualClock, so none of them sleeps; the threaded tests set
// the time before they start their threads.

#include <chrono>
#include <cstdint>
#include <latch>
#include <ostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "bucket.hpp"
#include "clock.hpp"
#include "limiter.hpp"
#include "lld_test.hpp"

using namespace ratelimit;
using namespace std::chrono_literals;

namespace ratelimit {
std::ostream& operator<<(std::ostream& out, Verdict verdict) { return out << to_string(verdict); }
std::ostream& operator<<(std::ostream& out, const Bucket& bucket) {
    return out << "{tokens " << bucket.tokens << ", credit " << bucket.credit << ", last "
               << bucket.last_ms << "ms}";
}
}  // namespace ratelimit

namespace {

constexpr Limit one_per_second{.capacity = 5, .tokens_per_second = 1};
constexpr Limit burst_3_rate_2{.capacity = 3, .tokens_per_second = 2};
constexpr Limit free_tier{.capacity = 5, .tokens_per_second = 1};
constexpr Limit paid_tier{.capacity = 20, .tokens_per_second = 10};

// The step 1 tests run on a limiter whose only tier is "standard".
TierTable one_tier(Limit limit) { return TierTable{{"standard", limit}}; }

TierTable free_and_paid() { return TierTable{{"free", free_tier}, {"paid", paid_tier}}; }

// The tokens `key` has now, or -1 if it is not tracked. A plain number is
// easier to compare and print than an optional.
std::int64_t tokens_of(const RateLimiter& limiter, const std::string& key) {
    return limiter.tokens(key).value_or(-1);
}

// Spends `count` tokens for `key` and checks that every one was allowed.
void spend(RateLimiter& limiter, const std::string& key, int count) {
    for (int i = 0; i < count; ++i) {
        LLD_CHECK(limiter.try_acquire(key).allowed());
    }
}

}  // namespace

// ---- 1. The bucket arithmetic, on its own -----------------------------------

LLD_TEST(prc_rate_s2_ac_1_1_a_new_bucket_is_full_and_earns_whole_tokens_at_its_rate) {
    const Bucket fresh = full_bucket(one_per_second, 100);
    LLD_CHECK_EQ(fresh, (Bucket{5, 0, 100}));
    const Bucket empty{0, 0, 0};
    LLD_CHECK_EQ(refilled(empty, one_per_second, 3000), (Bucket{3, 0, 3000}));
    LLD_CHECK_EQ(refilled(empty, burst_3_rate_2, 1000), (Bucket{2, 0, 1000}));
}

// [snippet:fraction-tests]
// The rule for fractions: earned units are carried, never rounded. Ten
// refills 100 ms apart at 1 token a second make exactly one token. Rounding
// each refill down would make none (0.1 rounds to 0 ten times), and rounding
// up would make ten.
LLD_TEST(prc_rate_s2_ac_1_2_part_earned_tokens_are_carried_so_small_steps_do_not_drift) {
    Bucket bucket{0, 0, 0};
    for (int step = 1; step <= 9; ++step) {
        bucket = refilled(bucket, one_per_second, step * 100);
        LLD_CHECK_EQ(bucket.tokens, 0);
    }
    LLD_CHECK_EQ(bucket.credit, 900);
    bucket = refilled(bucket, one_per_second, 1000);
    LLD_CHECK_EQ(bucket, (Bucket{1, 0, 1000}));

    // Uneven steps, 3 tokens a second: 1 ms at a time for 333 ms gives
    // 999 units, still no token; the 334th millisecond completes it.
    const Limit three{.capacity = 10, .tokens_per_second = 3};
    Bucket fine{0, 0, 0};
    for (int ms = 1; ms <= 333; ++ms) fine = refilled(fine, three, ms);
    LLD_CHECK_EQ(fine, (Bucket{0, 999, 333}));
    fine = refilled(fine, three, 334);
    LLD_CHECK_EQ(fine, (Bucket{1, 2, 334}));
    // The same 334 ms in one step gives the same bucket: the answer does
    // not depend on how often anyone looked.
    LLD_CHECK_EQ(refilled(Bucket{0, 0, 0}, three, 334), fine);
}
// [/snippet:fraction-tests]

LLD_TEST(prc_rate_s2_ac_1_3_a_full_bucket_stops_at_capacity_and_drops_its_part_token) {
    // 4 tokens and 600 units, then 1.5 s at 1 a second: 4 + 2.1 would be
    // 6.1, but the bucket stops at 5 and keeps nothing part earned.
    const Bucket nearly{4, 600, 0};
    LLD_CHECK_EQ(refilled(nearly, one_per_second, 1500), (Bucket{5, 0, 1500}));
    // A full bucket earns nothing more and stays exactly a fresh bucket.
    LLD_CHECK_EQ(refilled(full_bucket(one_per_second, 0), one_per_second, 9000),
                 full_bucket(one_per_second, 9000));
    // Idle for 2^53 ms (about 285,000 years) at the highest limits: no overflow.
    const Limit biggest{.capacity = max_limit_value, .tokens_per_second = max_limit_value};
    constexpr std::int64_t far_future = std::int64_t{1} << 53;
    LLD_CHECK_EQ(refilled(Bucket{0, 0, 0}, biggest, far_future),
                 (Bucket{max_limit_value, 0, far_future}));
}

LLD_TEST(prc_rate_s2_ac_1_4_time_until_is_rounded_up_and_exact_to_the_millisecond) {
    // Empty, 2 a second: 500 ms to one token. At 499 ms it is not there.
    const Bucket empty{0, 0, 0};
    LLD_CHECK_EQ(time_until(empty, burst_3_rate_2, 1).count(), 500);
    LLD_CHECK_EQ(refilled(empty, burst_3_rate_2, 499).tokens, 0);
    LLD_CHECK_EQ(refilled(empty, burst_3_rate_2, 500).tokens, 1);
    // 3 a second does not divide 1000 ms: 333.3 ms rounds up to 334.
    const Limit three{.capacity = 10, .tokens_per_second = 3};
    LLD_CHECK_EQ(time_until(empty, three, 1).count(), 334);
    LLD_CHECK_EQ(refilled(empty, three, 333).tokens, 0);
    LLD_CHECK_EQ(refilled(empty, three, 334).tokens, 1);
    // Credit already earned shortens the wait.
    LLD_CHECK_EQ(time_until(Bucket{0, 998, 0}, burst_3_rate_2, 1).count(), 1);
    // Enough tokens already: no wait. Several tokens: the time to all.
    LLD_CHECK_EQ(time_until(Bucket{2, 0, 0}, burst_3_rate_2, 2).count(), 0);
    LLD_CHECK_EQ(time_until(Bucket{1, 500, 0}, burst_3_rate_2, 3).count(), 750);
}

LLD_TEST(prc_rate_s2_ac_1_5_a_time_that_goes_back_earns_nothing_and_changes_nothing) {
    const Bucket bucket{1, 400, 5000};
    LLD_CHECK_EQ(refilled(bucket, one_per_second, 5000), bucket);
    LLD_CHECK_EQ(refilled(bucket, one_per_second, 4000), bucket);
    // A later look still counts from 5000, not from 4000.
    LLD_CHECK_EQ(refilled(bucket, one_per_second, 5600), (Bucket{2, 0, 5600}));
}

LLD_TEST(prc_rate_s2_ac_1_6_limits_out_of_range_are_refused_when_the_limiter_is_built) {
    ManualClock clock;
    // A lambda so each check below is one line: it builds a limiter whose
    // only tier has `limit` and throws whatever the constructor throws.
    const auto build = [&clock](Limit limit, std::size_t max_clients) {
        return RateLimiter(one_tier(limit), "standard", max_clients, clock).tracked_clients();
    };
    LLD_CHECK_THROWS(build({.capacity = 0, .tokens_per_second = 1}, 10), std::invalid_argument);
    LLD_CHECK_THROWS(build({.capacity = 1, .tokens_per_second = 0}, 10), std::invalid_argument);
    LLD_CHECK_THROWS(build({.capacity = max_limit_value + 1, .tokens_per_second = 1}, 10),
                     std::invalid_argument);
    LLD_CHECK_THROWS(build({.capacity = 1, .tokens_per_second = -5}, 10), std::invalid_argument);
    LLD_CHECK_THROWS(build(one_per_second, 0), std::invalid_argument);
    // A bad limit in any tier, a missing default, or no tiers at all.
    LLD_CHECK_THROWS(RateLimiter({{"free", free_tier}, {"bad", {.capacity = 0}}}, "free", 10,
                                 clock),
                     std::invalid_argument);
    LLD_CHECK_THROWS(RateLimiter(free_and_paid(), "gold", 10, clock), std::invalid_argument);
    LLD_CHECK_THROWS(RateLimiter(TierTable{}, "free", 10, clock), std::invalid_argument);
    // The largest allowed values are accepted.
    const RateLimiter biggest(
        one_tier({.capacity = max_limit_value, .tokens_per_second = max_limit_value}), "standard",
        1, clock);
    LLD_CHECK_EQ(biggest.tracked_clients(), std::size_t{0});
    LLD_CHECK_THROWS(clock.advance(-1ms), std::invalid_argument);
}

// ---- 2. The limiter, one thread ---------------------------------------------

LLD_TEST(prc_rate_s2_ac_2_1_a_client_may_burst_to_capacity_then_is_told_when_to_retry) {
    ManualClock clock;
    RateLimiter limiter(one_tier(burst_3_rate_2), "standard", 10, clock);
    const Decision first = limiter.try_acquire("alice");
    LLD_CHECK_EQ(first.verdict, Verdict::allowed);
    LLD_CHECK_EQ(first.remaining, 2);
    LLD_CHECK_EQ(first.retry_after.count(), 0);
    LLD_CHECK_EQ(limiter.try_acquire("alice").remaining, 1);
    LLD_CHECK_EQ(limiter.try_acquire("alice").remaining, 0);

    const Decision refused = limiter.try_acquire("alice");
    LLD_CHECK_EQ(refused.verdict, Verdict::no_tokens);
    LLD_CHECK(!refused.allowed());
    LLD_CHECK_EQ(refused.remaining, 0);
    LLD_CHECK_EQ(refused.retry_after.count(), 500);

    // Waiting one millisecond less than the hint is not enough; exactly
    // the hint is.
    clock.advance(499ms);
    const Decision early = limiter.try_acquire("alice");
    LLD_CHECK_EQ(early.verdict, Verdict::no_tokens);
    LLD_CHECK_EQ(early.retry_after.count(), 1);
    clock.advance(1ms);
    LLD_CHECK(limiter.try_acquire("alice").allowed());
}

LLD_TEST(prc_rate_s2_ac_2_2_each_key_has_its_own_bucket) {
    ManualClock clock;
    RateLimiter limiter(one_tier(burst_3_rate_2), "standard", 10, clock);
    spend(limiter, "alice", 3);
    LLD_CHECK_EQ(limiter.try_acquire("alice").verdict, Verdict::no_tokens);
    LLD_CHECK_EQ(limiter.try_acquire("bob").remaining, 2);
    LLD_CHECK_EQ(tokens_of(limiter, "alice"), 0);
    LLD_CHECK_EQ(tokens_of(limiter, "bob"), 2);
    // Keys are compared exactly: case matters.
    LLD_CHECK_EQ(limiter.try_acquire("Alice").remaining, 2);
}

LLD_TEST(prc_rate_s2_ac_2_3_refill_is_lazy_and_looking_changes_nothing) {
    ManualClock clock;
    RateLimiter limiter(one_tier(burst_3_rate_2), "standard", 10, clock);
    LLD_CHECK_EQ(tokens_of(limiter, "alice"), -1);  // unknown: not tracked
    LLD_CHECK_EQ(limiter.tracked_clients(), std::size_t{0});
    spend(limiter, "alice", 3);
    clock.advance(750ms);
    // 1.5 tokens earned: tokens() shows 1 and stores nothing.
    LLD_CHECK_EQ(tokens_of(limiter, "alice"), 1);
    LLD_CHECK_EQ(tokens_of(limiter, "alice"), 1);
    clock.advance(250ms);
    LLD_CHECK_EQ(tokens_of(limiter, "alice"), 2);
    // A long idle fills the bucket and no more.
    clock.advance(1h);
    LLD_CHECK_EQ(tokens_of(limiter, "alice"), 3);
    spend(limiter, "alice", 3);
    LLD_CHECK_EQ(limiter.try_acquire("alice").verdict, Verdict::no_tokens);
}

LLD_TEST(prc_rate_s2_ac_2_4_a_refused_request_spends_nothing_and_keeps_the_part_token) {
    ManualClock clock;
    RateLimiter limiter(one_tier(burst_3_rate_2), "standard", 10, clock);
    spend(limiter, "alice", 3);
    clock.advance(250ms);  // half a token
    const Decision refused = limiter.try_acquire("alice");
    LLD_CHECK_EQ(refused.verdict, Verdict::no_tokens);
    LLD_CHECK_EQ(refused.retry_after.count(), 250);
    // Many refusals at the same moment change nothing either.
    for (int i = 0; i < 5; ++i) {
        LLD_CHECK_EQ(limiter.try_acquire("alice").retry_after.count(), 250);
    }
    clock.advance(250ms);  // the second half
    const Decision allowed = limiter.try_acquire("alice");
    LLD_CHECK(allowed.allowed());
    LLD_CHECK_EQ(allowed.remaining, 0);
}

LLD_TEST(prc_rate_s2_ac_2_5_a_steady_clock_limiter_allows_the_first_burst) {
    // The production clock, used without waiting: a fresh client always
    // has a full bucket, whatever the time is.
    const SteadyClock clock;
    RateLimiter limiter(one_tier(burst_3_rate_2), "standard", 10, clock);
    spend(limiter, "alice", 3);
    LLD_CHECK(limiter.try_acquire("bob").allowed());
}

// ---- 3. A bounded table of clients ------------------------------------------

LLD_TEST(prc_rate_s2_ac_3_1_when_the_table_is_full_buckets_that_are_full_again_are_dropped) {
    ManualClock clock;
    RateLimiter limiter(one_tier(burst_3_rate_2), "standard", 2, clock);
    spend(limiter, "alice", 3);
    spend(limiter, "bob", 1);
    LLD_CHECK_EQ(limiter.tracked_clients(), std::size_t{2});
    clock.advance(500ms);  // bob is full again; alice has 1 of 3
    const Decision carol = limiter.try_acquire("carol");
    LLD_CHECK(carol.allowed());
    LLD_CHECK_EQ(carol.remaining, 2);
    LLD_CHECK_EQ(limiter.tracked_clients(), std::size_t{2});
    LLD_CHECK_EQ(tokens_of(limiter, "bob"), -1);   // dropped
    LLD_CHECK_EQ(tokens_of(limiter, "alice"), 1);  // kept, with its state
    // Dropping bob lost nothing: he comes back to the full bucket he had.
    clock.advance(1000ms);  // carol and alice full again
    LLD_CHECK_EQ(limiter.try_acquire("bob").remaining, 2);
    // A known client never needs room, even when the table is full.
    LLD_CHECK(limiter.try_acquire("bob").allowed());
}

LLD_TEST(prc_rate_s2_ac_3_2_no_full_bucket_means_a_new_client_is_refused_not_a_burst_leaked) {
    ManualClock clock;
    RateLimiter limiter(one_tier(burst_3_rate_2), "standard", 2, clock);
    spend(limiter, "alice", 3);  // full in 1500 ms
    spend(limiter, "bob", 2);    // full in 1000 ms
    const Decision carol = limiter.try_acquire("carol");
    LLD_CHECK_EQ(carol.verdict, Verdict::too_many_clients);
    LLD_CHECK_EQ(carol.remaining, 0);
    LLD_CHECK_EQ(carol.retry_after.count(), 1000);  // the soonest, bob's
    LLD_CHECK_EQ(limiter.tracked_clients(), std::size_t{2});
    LLD_CHECK_EQ(tokens_of(limiter, "carol"), -1);
    // The tracked clients go on as before.
    LLD_CHECK_EQ(limiter.try_acquire("bob").remaining, 0);
    LLD_CHECK_EQ(limiter.try_acquire("alice").verdict, Verdict::no_tokens);
    // bob spent his last token, so both are now 1500 ms from full.
    clock.advance(999ms);
    LLD_CHECK_EQ(limiter.try_acquire("carol").retry_after.count(), 501);
    clock.advance(501ms);
    LLD_CHECK(limiter.try_acquire("carol").allowed());
    LLD_CHECK_EQ(tokens_of(limiter, "alice"), -1);  // both full, both dropped
    LLD_CHECK_EQ(tokens_of(limiter, "bob"), -1);
    LLD_CHECK_EQ(limiter.tracked_clients(), std::size_t{1});
}

LLD_TEST(prc_rate_s2_ac_3_3_every_full_bucket_is_dropped_in_one_sweep) {
    ManualClock clock;
    RateLimiter limiter(one_tier(burst_3_rate_2), "standard", 3, clock);
    spend(limiter, "a", 1);
    spend(limiter, "b", 1);
    spend(limiter, "c", 3);
    clock.advance(500ms);  // a and b full; c has 1
    LLD_CHECK(limiter.try_acquire("d").allowed());
    LLD_CHECK_EQ(limiter.tracked_clients(), std::size_t{2});  // c and d
    LLD_CHECK(limiter.try_acquire("e").allowed());              // room without a sweep
    LLD_CHECK_EQ(limiter.tracked_clients(), std::size_t{3});
}

// ---- 4. Real threads (label: concurrency) -----------------------------------

namespace {

// Starts `threads` threads that wait at a latch so they all begin at once,
// then each runs body(t) with its own number t. Returns after all have
// finished: std::jthread joins when the vector is destroyed.
template <typename Body>
void run_together(int threads, Body body) {
    std::latch start_together(threads);
    std::vector<std::jthread> pool;
    pool.reserve(static_cast<std::size_t>(threads));
    for (int t = 0; t < threads; ++t) {
        pool.emplace_back([&start_together, &body, t] {
            start_together.arrive_and_wait();
            body(t);
        });
    }
}

int sum(const std::vector<int>& values) {
    int total = 0;
    for (const int value : values) total += value;
    return total;
}

}  // namespace

// [snippet:thread-tests]
// Thirty-two threads race for one client's 10 tokens with time standing
// still. Exactly 10 may win, every round, and every loser must be told
// no_tokens.
LLD_TEST(prc_rate_s2_ac_4_1_threads_racing_for_one_bucket_get_exactly_its_capacity) {
    constexpr int threads = 32;
    for (int round = 0; round < 50; ++round) {
        ManualClock clock;
        RateLimiter limiter(one_tier({.capacity = 10, .tokens_per_second = 1}), "standard", 4,
                            clock);
        // Each thread writes only its own element, so the writes do not
        // race; the joins make them visible here.
        std::vector<int> won(threads, 0);
        std::vector<int> wrong(threads, 0);
        run_together(threads, [&](int t) {
            const Decision decision = limiter.try_acquire("shared");
            const auto slot = static_cast<std::size_t>(t);
            won[slot] = decision.allowed() ? 1 : 0;
            wrong[slot] = !decision.allowed() && decision.verdict != Verdict::no_tokens ? 1 : 0;
        });
        LLD_CHECK_EQ(sum(won), 10);
        LLD_CHECK_EQ(sum(wrong), 0);
        LLD_CHECK_EQ(tokens_of(limiter, "shared"), 0);
    }
}
// [/snippet:thread-tests]

// Thirty-two new clients arrive at once with room for 8. A bucket that has
// just spent a token is not full, so nothing can be dropped: exactly 8 are
// admitted and 24 are told too_many_clients.
LLD_TEST(prc_rate_s2_ac_4_2_threads_adding_clients_never_exceed_the_table_bound) {
    constexpr int threads = 32;
    for (int round = 0; round < 50; ++round) {
        ManualClock clock;
        RateLimiter limiter(one_tier(burst_3_rate_2), "standard", 8, clock);
        std::vector<int> admitted(threads, 0);
        std::vector<int> crowded(threads, 0);
        run_together(threads, [&](int t) {
            const Decision decision = limiter.try_acquire("client-" + std::to_string(t));
            const auto slot = static_cast<std::size_t>(t);
            admitted[slot] = decision.allowed() ? 1 : 0;
            crowded[slot] = decision.verdict == Verdict::too_many_clients ? 1 : 0;
        });
        LLD_CHECK_EQ(sum(admitted), 8);
        LLD_CHECK_EQ(sum(crowded), 24);
        LLD_CHECK_EQ(limiter.tracked_clients(), std::size_t{8});
    }
}

// Sixteen threads each make 20 requests spread over 4 shared clients,
// while 4 more threads keep reading tokens() and tracked_clients(). With
// time standing still the four buckets hold 4 * 5 = 20 tokens in all, so
// exactly 20 of the 320 requests are allowed.
LLD_TEST(prc_rate_s2_ac_4_3_mixed_requests_and_reads_spend_exactly_the_tokens_there_are) {
    constexpr int requesters = 16;
    constexpr int readers = 4;
    for (int round = 0; round < 20; ++round) {
        ManualClock clock;
        clock.advance(10s);
        RateLimiter limiter(one_tier({.capacity = 5, .tokens_per_second = 3}), "standard", 4,
                            clock);
        std::vector<int> won(requesters, 0);
        std::vector<int> bad_reads(readers, 0);
        run_together(requesters + readers, [&](int t) {
            if (t < requesters) {
                int mine = 0;
                for (int i = 0; i < 20; ++i) {
                    const std::string key = "k" + std::to_string((t + i) % 4);
                    mine += limiter.try_acquire(key).allowed() ? 1 : 0;
                }
                won[static_cast<std::size_t>(t)] = mine;
            } else {
                int bad = 0;
                for (int i = 0; i < 50; ++i) {
                    const std::int64_t left = tokens_of(limiter, "k" + std::to_string(i % 4));
                    if (left < -1 || left > 5) ++bad;
                    if (limiter.tracked_clients() > 4) ++bad;
                }
                bad_reads[static_cast<std::size_t>(t - requesters)] = bad;
            }
        });
        LLD_CHECK_EQ(sum(won), 20);
        LLD_CHECK_EQ(sum(bad_reads), 0);
        for (int k = 0; k < 4; ++k) {
            LLD_CHECK_EQ(tokens_of(limiter, "k" + std::to_string(k)), 0);
        }
    }
}

// ---- 5. Tiers, one thread (new in step 2) -----------------------------------

LLD_TEST(prc_rate_s2_ac_5_1_clients_start_on_the_default_tier_and_unknown_tiers_are_refused) {
    ManualClock clock;
    RateLimiter limiter(free_and_paid(), "free", 10, clock);
    LLD_CHECK_EQ(limiter.tier_of("alice"), std::string("free"));
    LLD_CHECK(!limiter.set_tier("alice", "gold"));
    LLD_CHECK_EQ(limiter.tier_of("alice"), std::string("free"));
    // Setting the tier of a client with no bucket only records it, and its
    // first request gets a full bucket of that tier.
    LLD_CHECK(limiter.set_tier("bob", "paid"));
    LLD_CHECK_EQ(limiter.tier_of("bob"), std::string("paid"));
    LLD_CHECK_EQ(limiter.tracked_clients(), std::size_t{0});
    LLD_CHECK_EQ(limiter.try_acquire("bob").remaining, 19);
    LLD_CHECK_EQ(limiter.try_acquire("alice").remaining, 4);
    // Back to the default tier.
    LLD_CHECK(limiter.set_tier("bob", "free"));
    LLD_CHECK_EQ(limiter.tier_of("bob"), std::string("free"));
    LLD_CHECK_EQ(tokens_of(limiter, "bob"), 4);  // used 1 of 5
}

// [snippet:tier-tests]
// An upgrade keeps what was used: a free client that used its 5 gets
// 20 - 5 = 15 more at once, so the burst at that moment is 20, the paid
// capacity, and not 5 + 20.
LLD_TEST(prc_rate_s2_ac_5_2_an_upgrade_keeps_what_was_used_so_a_burst_never_exceeds_capacity) {
    ManualClock clock;
    RateLimiter limiter(free_and_paid(), "free", 10, clock);
    spend(limiter, "alice", 5);
    LLD_CHECK_EQ(limiter.try_acquire("alice").verdict, Verdict::no_tokens);
    LLD_CHECK(limiter.set_tier("alice", "paid"));
    LLD_CHECK_EQ(tokens_of(limiter, "alice"), 15);
    spend(limiter, "alice", 15);
    const Decision refused = limiter.try_acquire("alice");
    LLD_CHECK_EQ(refused.verdict, Verdict::no_tokens);
    LLD_CHECK_EQ(refused.retry_after.count(), 100);  // paid: 10 a second
}

// The time before the change is earned at the old rate, with its part
// token: 2.5 s on free is 2 tokens and 500 units. Paying out at the new
// rate instead would fill the paid bucket, which no paid client would have
// at that moment.
LLD_TEST(prc_rate_s2_ac_5_3_an_upgrade_does_not_pay_out_backwards_and_keeps_the_part_token) {
    ManualClock clock;
    RateLimiter limiter(free_and_paid(), "free", 10, clock);
    spend(limiter, "alice", 5);
    clock.advance(2500ms);
    LLD_CHECK(limiter.set_tier("alice", "paid"));
    LLD_CHECK_EQ(tokens_of(limiter, "alice"), 17);  // used 5 - 2 = 3
    clock.advance(50ms);  // 500 more units at 10 a second completes a token
    LLD_CHECK_EQ(tokens_of(limiter, "alice"), 18);
}
// [/snippet:tier-tests]

LLD_TEST(prc_rate_s2_ac_5_4_a_downgrade_keeps_what_was_used_and_a_client_can_owe_tokens) {
    ManualClock clock;
    RateLimiter limiter(free_and_paid(), "free", 10, clock);
    LLD_CHECK(limiter.set_tier("alice", "paid"));
    spend(limiter, "alice", 3);  // 17 left of 20
    LLD_CHECK(limiter.set_tier("alice", "free"));
    LLD_CHECK_EQ(tokens_of(limiter, "alice"), 2);  // 5 - 3
    spend(limiter, "alice", 2);
    LLD_CHECK_EQ(limiter.try_acquire("alice").verdict, Verdict::no_tokens);

    // A client that used more than the smaller capacity owes the rest.
    LLD_CHECK(limiter.set_tier("bob", "paid"));
    spend(limiter, "bob", 17);
    LLD_CHECK(limiter.set_tier("bob", "free"));
    LLD_CHECK_EQ(tokens_of(limiter, "bob"), -12);  // 5 - 17
    const Decision owed = limiter.try_acquire("bob");
    LLD_CHECK_EQ(owed.verdict, Verdict::no_tokens);
    LLD_CHECK_EQ(owed.remaining, 0);
    LLD_CHECK_EQ(owed.retry_after.count(), 13000);  // 13 tokens at 1 a second
    clock.advance(12999ms);
    LLD_CHECK_EQ(limiter.try_acquire("bob").verdict, Verdict::no_tokens);
    clock.advance(1ms);
    const Decision paid_back = limiter.try_acquire("bob");
    LLD_CHECK(paid_back.allowed());
    LLD_CHECK_EQ(paid_back.remaining, 0);
}

// Switching tiers back and forth at one moment forgives nothing: the used
// count goes along with the client.
LLD_TEST(prc_rate_s2_ac_5_5_switching_back_and_forth_does_not_reset_the_burst) {
    ManualClock clock;
    RateLimiter limiter(free_and_paid(), "free", 10, clock);
    LLD_CHECK(limiter.set_tier("alice", "paid"));
    spend(limiter, "alice", 17);
    for (int i = 0; i < 3; ++i) {
        LLD_CHECK(limiter.set_tier("alice", "free"));
        LLD_CHECK(limiter.set_tier("alice", "paid"));
    }
    LLD_CHECK_EQ(tokens_of(limiter, "alice"), 3);
    spend(limiter, "alice", 3);  // 20 in all
    LLD_CHECK_EQ(limiter.try_acquire("alice").verdict, Verdict::no_tokens);
    // Setting the tier a client already has changes nothing.
    LLD_CHECK(limiter.set_tier("alice", "paid"));
    LLD_CHECK_EQ(tokens_of(limiter, "alice"), 0);
}

LLD_TEST(prc_rate_s2_ac_5_6_a_full_bucket_stays_full_and_a_dropped_client_keeps_its_tier) {
    ManualClock clock;
    RateLimiter limiter(free_and_paid(), "free", 1, clock);
    LLD_CHECK_EQ(limiter.try_acquire("bob").remaining, 4);
    clock.advance(1s);  // bob full again on free
    LLD_CHECK(limiter.set_tier("bob", "paid"));
    LLD_CHECK_EQ(tokens_of(limiter, "bob"), 20);  // full stays full
    spend(limiter, "bob", 1);
    clock.advance(100ms);  // full again at the paid rate
    LLD_CHECK(limiter.try_acquire("carol").allowed());  // bob's bucket is dropped
    LLD_CHECK_EQ(tokens_of(limiter, "bob"), -1);
    LLD_CHECK_EQ(limiter.tier_of("bob"), std::string("paid"));
    clock.advance(1s);  // carol full again on free
    LLD_CHECK_EQ(limiter.try_acquire("bob").remaining, 19);  // a paid bucket
}

// Each tracked client is judged by its own tier: alice (free, empty) is
// full in 5000 ms, bob (paid, empty) in 2000 ms.
LLD_TEST(prc_rate_s2_ac_5_7_making_room_uses_each_clients_own_tier) {
    ManualClock clock;
    RateLimiter limiter(free_and_paid(), "free", 2, clock);
    LLD_CHECK(limiter.set_tier("bob", "paid"));
    spend(limiter, "alice", 5);
    spend(limiter, "bob", 20);
    const Decision carol = limiter.try_acquire("carol");
    LLD_CHECK_EQ(carol.verdict, Verdict::too_many_clients);
    LLD_CHECK_EQ(carol.retry_after.count(), 2000);
    clock.advance(1999ms);
    LLD_CHECK_EQ(limiter.try_acquire("carol").verdict, Verdict::too_many_clients);
    clock.advance(1ms);
    LLD_CHECK(limiter.try_acquire("carol").allowed());
    LLD_CHECK_EQ(tokens_of(limiter, "bob"), -1);   // bob, full, was dropped
    LLD_CHECK_EQ(tokens_of(limiter, "alice"), 2);  // alice, 2 of 5, was kept
}

// ---- 6. Tier changes while requests are in flight (label: concurrency) -----

// One request first, so 1 of 5 is used. Then 32 threads make one request
// each while one more upgrades the client to paid. If the upgrade lands
// first, 19 win; if it lands last, 4 win and 15 are left. Whenever it
// lands, the used count goes along with the client, so wins plus the
// tokens left is exactly 20 - 1 = 19: never a burst above 20.
LLD_TEST(prc_rate_s2_ac_6_1_an_upgrade_during_a_race_never_gives_more_than_paid_capacity) {
    constexpr int racers = 32;
    for (int round = 0; round < 50; ++round) {
        ManualClock clock;
        RateLimiter limiter(free_and_paid(), "free", 4, clock);
        LLD_CHECK(limiter.try_acquire("alice").allowed());
        std::vector<int> won(racers, 0);
        int upgraded = 0;  // written by the upgrading thread only
        run_together(racers + 1, [&](int t) {
            if (t == racers) {
                upgraded = limiter.set_tier("alice", "paid") ? 1 : 0;
                return;
            }
            won[static_cast<std::size_t>(t)] = limiter.try_acquire("alice").allowed() ? 1 : 0;
        });
        const int wins = sum(won);
        LLD_CHECK_EQ(upgraded, 1);
        LLD_CHECK(wins >= 4 && wins <= 19);
        LLD_CHECK_EQ(tokens_of(limiter, "alice"), std::int64_t{19 - wins});
    }
}

// The same with a downgrade from paid to free. If k racers win before it
// lands, the used count is 1 + k and the free tier allows 4 - k more (if
// that is above zero), so the race wins max(k, 4), from 4 to 19. What
// always holds: the client ends with 5 - (1 + wins) tokens.
LLD_TEST(prc_rate_s2_ac_6_2_a_downgrade_during_a_race_keeps_the_used_count_exact) {
    constexpr int racers = 32;
    for (int round = 0; round < 50; ++round) {
        ManualClock clock;
        RateLimiter limiter(free_and_paid(), "free", 4, clock);
        LLD_CHECK(limiter.set_tier("alice", "paid"));
        LLD_CHECK(limiter.try_acquire("alice").allowed());
        std::vector<int> won(racers, 0);
        run_together(racers + 1, [&](int t) {
            if (t == racers) {
                static_cast<void>(limiter.set_tier("alice", "free"));
                return;
            }
            won[static_cast<std::size_t>(t)] = limiter.try_acquire("alice").allowed() ? 1 : 0;
        });
        const int wins = sum(won);
        LLD_CHECK(wins >= 4 && wins <= 19);
        LLD_CHECK_EQ(tokens_of(limiter, "alice"), std::int64_t{4 - wins});
        LLD_CHECK_EQ(limiter.tier_of("alice"), std::string("free"));
    }
}

// One thread switches the client between tiers 40 times (ending on free),
// 16 threads make 10 requests each, and one more reads tier_of and tokens.
// Wins never pass 19, the paid capacity less the one used first, and the
// client ends with 5 - (1 + wins) tokens. A reader never sees a bucket
// outside -15 to 20 (at most 20 used, on either tier).
LLD_TEST(prc_rate_s2_ac_6_3_tier_switches_requests_and_reads_together_stay_within_capacity) {
    constexpr int requesters = 16;
    for (int round = 0; round < 20; ++round) {
        ManualClock clock;
        RateLimiter limiter(free_and_paid(), "free", 4, clock);
        LLD_CHECK(limiter.try_acquire("alice").allowed());
        std::vector<int> won(requesters, 0);
        int bad_reads = 0;  // written by the reader thread only
        run_together(requesters + 2, [&](int t) {
            if (t == requesters) {
                for (int i = 0; i < 40; ++i) {
                    static_cast<void>(limiter.set_tier("alice", i % 2 == 0 ? "paid" : "free"));
                }
            } else if (t == requesters + 1) {
                for (int i = 0; i < 40; ++i) {
                    const std::string tier = limiter.tier_of("alice");
                    const std::int64_t left = tokens_of(limiter, "alice");
                    if (tier != "free" && tier != "paid") ++bad_reads;
                    if (left < -15 || left > 20) ++bad_reads;
                }
            } else {
                int mine = 0;
                for (int i = 0; i < 10; ++i) {
                    mine += limiter.try_acquire("alice").allowed() ? 1 : 0;
                }
                won[static_cast<std::size_t>(t)] = mine;
            }
        });
        const int wins = sum(won);
        LLD_CHECK(wins >= 4 && wins <= 19);
        LLD_CHECK_EQ(tokens_of(limiter, "alice"), std::int64_t{4 - wins});
        LLD_CHECK_EQ(bad_reads, 0);
    }
}
