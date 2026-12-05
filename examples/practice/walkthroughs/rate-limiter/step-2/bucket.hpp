#pragma once

#include <chrono>
#include <cstdint>

namespace ratelimit {

// [snippet:limit]
// How much one client may do: a burst of up to `capacity` requests at the
// same moment, and after that `tokens_per_second` more each second.
// Both are whole numbers from 1 to max_limit_value. The upper bound keeps
// every product in refilled() far inside std::int64_t (see there).
struct Limit {
    std::int64_t capacity = 1;
    std::int64_t tokens_per_second = 1;

    friend bool operator==(const Limit&, const Limit&) = default;
};

inline constexpr std::int64_t max_limit_value = 1'000'000;

// Throws std::invalid_argument unless capacity and tokens_per_second are
// both from 1 to max_limit_value. The limiter calls it once, when it is
// built, so a set-up mistake is found at start-up and not at the first
// request.
void validate(const Limit& limit);
// [/snippet:limit]

// [snippet:bucket]
// The part of a token that has been earned but not yet completed is kept
// in "units": one unit is what a rate of 1 token per second earns in one
// millisecond, so 1000 units make one token. Every rate is a whole number
// of tokens per second, so one millisecond at any rate earns a whole
// number of units, and no rounding ever happens during a refill.
inline constexpr std::int64_t units_per_token = 1000;

// One client's token bucket, as plain numbers. A value type: the limiter
// keeps one per client key, and the functions below take and return
// buckets by value, so the arithmetic can be tested on its own.
//
// Step 2: tokens can be below zero. After a move to a tier with a smaller
// capacity, a client that has already used more than the new capacity owes
// the difference and earns it back before it is allowed again (see
// with_limit).
struct Bucket {
    std::int64_t tokens = 0;   // whole tokens: capacity at most; below 0 is owed
    std::int64_t credit = 0;   // the next token, part earned: 0 to 999 units
    std::int64_t last_ms = 0;  // when the bucket was last brought up to date

    friend bool operator==(const Bucket&, const Bucket&) = default;
};

// A bucket for a client seen for the first time: full, nothing part
// earned, up to date at now_ms. A new client may burst at once.
[[nodiscard]] Bucket full_bucket(const Limit& limit, std::int64_t now_ms);

// The same bucket brought up to date at now_ms: it earns
// tokens_per_second units for every millisecond since last_ms, every 1000
// units become one whole token, and the rest stays in credit for next
// time. A bucket never holds more than capacity tokens, and a full bucket
// keeps no credit (it is the same as a fresh one). A now_ms that is not
// later than last_ms earns nothing and leaves the bucket unchanged.
[[nodiscard]] Bucket refilled(Bucket bucket, const Limit& limit, std::int64_t now_ms);

// How long until `bucket` (already up to date) holds at least `wanted`
// tokens, if nobody spends any: zero if it already does. Rounded up to a
// whole millisecond, so after exactly this long the tokens are there,
// and one millisecond earlier they are not. `wanted` must be from 1 to
// capacity.
[[nodiscard]] std::chrono::milliseconds time_until(const Bucket& bucket, const Limit& limit,
                                                   std::int64_t wanted);
// [/snippet:bucket]

// [snippet:with-limit]
// Step 2. The same bucket moved from `old_limit` to `new_limit`, for a
// client whose tier changed. `bucket` must already be up to date under
// old_limit, so the time before the change was earned at the old rate.
//
// The rule: the client keeps what it has USED, not what it has LEFT.
// used = old capacity - tokens; afterwards tokens = new capacity - used.
//   free (5) with 0 left, moved to paid (20): 20 - 5 = 15 left
//   paid (20) with 17 left, moved to free (5): 5 - 3 = 2 left
//   paid (20) with 3 left, moved to free (5):  5 - 17 = -12, owed
// So all the requests a client makes at one moment, across any number of
// tier changes, never add up to more than the largest capacity it held
// (each one needs used to stay at or below the capacity of the moment).
// A full bucket stays full, which keeps dropping full buckets harmless.
// Credit, the part-earned token, is kept as it is: a unit is worth the
// same under every rate.
[[nodiscard]] Bucket with_limit(Bucket bucket, const Limit& old_limit, const Limit& new_limit);
// [/snippet:with-limit]

}  // namespace ratelimit
