#include "limiter.hpp"

#include <algorithm>
#include <stdexcept>

namespace ratelimit {

std::string_view to_string(Verdict verdict) {
    switch (verdict) {
        case Verdict::allowed: return "allowed";
        case Verdict::no_tokens: return "no tokens";
        case Verdict::too_many_clients: return "too many clients";
    }
    return "unknown";
}

RateLimiter::RateLimiter(Limit limit, std::size_t max_clients, const Clock& clock)
    : limit_(limit), max_clients_(max_clients), clock_(&clock) {
    validate(limit_);
    if (max_clients_ == 0) {
        throw std::invalid_argument("max_clients must be at least 1");
    }
}

// [snippet:try-acquire]
Decision RateLimiter::try_acquire(const std::string& key) {
    // One lock for the whole call. Without it, two threads could both see
    // one token left and both spend it.
    const std::scoped_lock lock(mutex_);
    const std::int64_t now = now_ms(*clock_);

    auto found = buckets_.find(key);
    if (found == buckets_.end()) {
        // A new client. Make room only when the table is full, so the
        // sweep over every bucket is paid only then.
        if (buckets_.size() >= max_clients_) {
            drop_full_buckets(now);
        }
        if (buckets_.size() >= max_clients_) {
            return {Verdict::too_many_clients, 0, time_until_a_bucket_is_full(now)};
        }
        // emplace returns {iterator, inserted}; .first is the iterator to
        // the new entry. The new client starts with a full bucket.
        found = buckets_.emplace(key, full_bucket(limit_, now)).first;
    }

    // A reference into the map, used only while the lock is held. Nothing
    // below inserts or erases, so it stays valid.
    Bucket& bucket = found->second;
    bucket = refilled(bucket, limit_, now);  // the lazy refill
    if (bucket.tokens == 0) {
        // Refused: nothing is spent, and credit is kept, so the wait
        // below is exact.
        return {Verdict::no_tokens, 0, time_until(bucket, limit_, 1)};
    }
    --bucket.tokens;
    return {Verdict::allowed, bucket.tokens, std::chrono::milliseconds{0}};
}
// [/snippet:try-acquire]

std::optional<std::int64_t> RateLimiter::tokens(const std::string& key) const {
    const std::scoped_lock lock(mutex_);
    const auto found = buckets_.find(key);
    if (found == buckets_.end()) {
        return std::nullopt;
    }
    // Brings a copy up to date and reports it; the stored bucket is not
    // touched, so looking never changes a later answer.
    return refilled(found->second, limit_, now_ms(*clock_)).tokens;
}

std::size_t RateLimiter::tracked_clients() const {
    const std::scoped_lock lock(mutex_);
    return buckets_.size();
}

// [snippet:drop-full]
void RateLimiter::drop_full_buckets(std::int64_t now) {
    // std::erase_if (C++20) removes every entry for which the lambda says
    // true. The lambda takes one map entry, a key and bucket pair, and
    // captures `this` to reach limit_. It asks whether the bucket would be
    // full now; it does not store the refill, because the bucket is either
    // dropped or left exactly as it was.
    std::erase_if(buckets_, [this, now](const auto& entry) {
        return refilled(entry.second, limit_, now).tokens == limit_.capacity;
    });
}
// [/snippet:drop-full]

std::chrono::milliseconds RateLimiter::time_until_a_bucket_is_full(std::int64_t now) const {
    // Called only when the table is full and none of its buckets are, so
    // there is at least one bucket and every wait is above zero.
    std::chrono::milliseconds soonest = std::chrono::milliseconds::max();
    for (const auto& entry : buckets_) {
        // entry.second is the bucket; the key is not needed here.
        const Bucket current = refilled(entry.second, limit_, now);
        soonest = std::min(soonest, time_until(current, limit_, limit_.capacity));
    }
    return soonest;
}

}  // namespace ratelimit
