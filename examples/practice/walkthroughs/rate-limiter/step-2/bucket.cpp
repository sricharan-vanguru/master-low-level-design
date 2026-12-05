#include "bucket.hpp"

#include <algorithm>
#include <stdexcept>

namespace ratelimit {

void validate(const Limit& limit) {
    const auto in_range = [](std::int64_t value) { return value >= 1 && value <= max_limit_value; };
    if (!in_range(limit.capacity) || !in_range(limit.tokens_per_second)) {
        throw std::invalid_argument("capacity and tokens_per_second must be 1 to 1000000");
    }
}

Bucket full_bucket(const Limit& limit, std::int64_t now_ms) {
    return Bucket{limit.capacity, 0, now_ms};
}

// [snippet:refill]
Bucket refilled(Bucket bucket, const Limit& limit, std::int64_t now_ms) {
    // No time has passed, or the time is earlier than last time (a steady
    // clock never does this; it is handled so that a wrong clock cannot
    // hand out tokens). last_ms is not moved back either.
    if (now_ms <= bucket.last_ms) {
        return bucket;
    }
    std::int64_t elapsed_ms = now_ms - bucket.last_ms;
    // The bucket now accounts for every millisecond up to now_ms. Moving
    // last_ms to now_ms, and not "to the moment the last whole token was
    // earned", is safe because the part-earned token is kept in credit:
    // nothing is lost and nothing is counted twice, so there is no drift.
    bucket.last_ms = now_ms;

    // At the slowest rate (1 per second) the bucket is full after
    // (capacity - tokens) * 1000 ms. Any longer gap cannot add more, so it
    // is cut to that length. Step 1 used capacity * 1000, the time from
    // empty; in step 2 tokens can be below zero (owed after a downgrade),
    // so the gap to full can be longer. tokens is at least
    // 1 - max_limit_value, so this keeps elapsed_ms * tokens_per_second
    // below 2 * 10^9 * 10^6 = 2 * 10^15 after a client is idle for a
    // year, well inside std::int64_t (about 9.2 * 10^18).
    elapsed_ms = std::min(elapsed_ms, (limit.capacity - bucket.tokens) * units_per_token);

    bucket.credit += elapsed_ms * limit.tokens_per_second;  // earned units
    bucket.tokens += bucket.credit / units_per_token;       // whole tokens out
    bucket.credit %= units_per_token;                       // the rest stays

    // The rule for a full bucket: it stops earning, and it throws away any
    // part-earned token, so a full bucket is exactly a fresh one.
    if (bucket.tokens >= limit.capacity) {
        bucket.tokens = limit.capacity;
        bucket.credit = 0;
    }
    return bucket;
}
// [/snippet:refill]

// [snippet:time-until]
std::chrono::milliseconds time_until(const Bucket& bucket, const Limit& limit,
                                     std::int64_t wanted) {
    if (bucket.tokens >= wanted) {
        return std::chrono::milliseconds{0};
    }
    // Units still to earn: the missing whole tokens (including any owed),
    // less what is already part earned. Always at least 1, because credit
    // is below 1000.
    const std::int64_t units_needed = (wanted - bucket.tokens) * units_per_token - bucket.credit;
    // Each millisecond earns tokens_per_second units. (a + b - 1) / b is
    // a / b rounded up, for positive whole numbers: a wait rounded down
    // would come back a millisecond too early and be refused again.
    const std::int64_t rate = limit.tokens_per_second;
    return std::chrono::milliseconds{(units_needed + rate - 1) / rate};
}
// [/snippet:time-until]

// [snippet:with-limit-body]
Bucket with_limit(Bucket bucket, const Limit& old_limit, const Limit& new_limit) {
    const std::int64_t used = old_limit.capacity - bucket.tokens;  // 0 or more
    bucket.tokens = new_limit.capacity - used;  // may be below 0: owed
    // used is 0 only for a full bucket, which has no credit, so a full
    // bucket stays exactly a fresh one under the new limit.
    return bucket;
}
// [/snippet:with-limit-body]

}  // namespace ratelimit
