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
struct Bucket {
    std::int64_t tokens = 0;   // whole tokens ready to spend: 0 to capacity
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

}  // namespace ratelimit
