#include "limiter.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace ratelimit {

std::string_view to_string(Verdict verdict) {
    switch (verdict) {
        case Verdict::allowed: return "allowed";
        case Verdict::no_tokens: return "no tokens";
        case Verdict::too_many_clients: return "too many clients";
    }
    return "unknown";
}

RateLimiter::RateLimiter(TierTable tiers, std::string default_tier, std::size_t max_clients,
                         const Clock& clock)
    : tiers_(std::move(tiers)),
      default_tier_(std::move(default_tier)),
      max_clients_(max_clients),
      clock_(&clock) {
    // The members are built before this body runs, so the checks read the
    // members: `tiers` and `default_tier` have been moved from.
    if (tiers_.empty()) {
        throw std::invalid_argument("at least one tier is needed");
    }
    // Each map entry is a pair; the structured binding names its parts.
    for (const auto& [name, limit] : tiers_) {
        validate(limit);
    }
    if (!tiers_.contains(default_tier_)) {
        throw std::invalid_argument("the default tier is not one of the tiers");
    }
    if (max_clients_ == 0) {
        throw std::invalid_argument("max_clients must be at least 1");
    }
}

// [snippet:limit-for]
const Limit& RateLimiter::limit_for(const std::string& key) const {
    const auto assigned = tiers_of_.find(key);
    const std::string& tier = assigned == tiers_of_.end() ? default_tier_ : assigned->second;
    // Every name in tiers_of_ was checked by set_tier, and default_tier_
    // by the constructor, so find() cannot miss. tiers_ never changes, so
    // the reference stays valid for the limiter's whole life.
    return tiers_.find(tier)->second;
}
// [/snippet:limit-for]

// [snippet:try-acquire]
Decision RateLimiter::try_acquire(const std::string& key) {
    // One lock for the whole call. Without it, two threads could both see
    // one token left and both spend it.
    const std::scoped_lock lock(mutex_);
    const std::int64_t now = now_ms(*clock_);
    const Limit& limit = limit_for(key);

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
        found = buckets_.emplace(key, full_bucket(limit, now)).first;
    }

    // A reference into the map, used only while the lock is held. Nothing
    // below inserts or erases, so it stays valid.
    Bucket& bucket = found->second;
    bucket = refilled(bucket, limit, now);  // the lazy refill
    // `<= 0`, not `== 0` as in step 1: a client that owes tokens after a
    // downgrade has fewer than none.
    if (bucket.tokens <= 0) {
        // Refused: nothing is spent, and credit is kept, so the wait
        // below is exact.
        return {Verdict::no_tokens, 0, time_until(bucket, limit, 1)};
    }
    --bucket.tokens;
    return {Verdict::allowed, bucket.tokens, std::chrono::milliseconds{0}};
}
// [/snippet:try-acquire]

// [snippet:set-tier]
bool RateLimiter::set_tier(const std::string& key, std::string_view tier) {
    // tiers_ never changes, so it is read before taking the lock.
    const auto new_tier = tiers_.find(tier);
    if (new_tier == tiers_.end()) {
        return false;
    }
    const std::scoped_lock lock(mutex_);
    const auto found = buckets_.find(key);
    if (found != buckets_.end()) {
        const Limit& old_limit = limit_for(key);  // still the old tier here
        // First the time up to now is earned at the OLD rate: an upgrade
        // does not pay out backwards for time spent on the free tier.
        const Bucket settled = refilled(found->second, old_limit, now_ms(*clock_));
        // Then keep what was used: see with_limit in bucket.hpp.
        found->second = with_limit(settled, old_limit, new_tier->second);
    }
    // Only clients off the default tier are recorded, so the map holds
    // just the exceptions.
    if (new_tier->first == default_tier_) {
        tiers_of_.erase(key);
    } else {
        tiers_of_.insert_or_assign(key, new_tier->first);
    }
    return true;
}
// [/snippet:set-tier]

std::string RateLimiter::tier_of(const std::string& key) const {
    const std::scoped_lock lock(mutex_);
    const auto assigned = tiers_of_.find(key);
    return assigned == tiers_of_.end() ? default_tier_ : assigned->second;
}

std::optional<std::int64_t> RateLimiter::tokens(const std::string& key) const {
    const std::scoped_lock lock(mutex_);
    const auto found = buckets_.find(key);
    if (found == buckets_.end()) {
        return std::nullopt;
    }
    // Brings a copy up to date and reports it; the stored bucket is not
    // touched, so looking never changes a later answer.
    return refilled(found->second, limit_for(key), now_ms(*clock_)).tokens;
}

std::size_t RateLimiter::tracked_clients() const {
    const std::scoped_lock lock(mutex_);
    return buckets_.size();
}

// [snippet:drop-full]
void RateLimiter::drop_full_buckets(std::int64_t now) {
    // std::erase_if (C++20) removes every entry for which the lambda says
    // true. The lambda takes one map entry, a key and bucket pair, and
    // captures `this` to reach limit_for. It asks whether the bucket would
    // be full now; it does not store the refill, because the bucket is
    // either dropped or left exactly as it was. The client's tier is kept
    // in tiers_of_, so dropping the bucket does not forget an upgrade.
    std::erase_if(buckets_, [this, now](const auto& entry) {
        const Limit& limit = limit_for(entry.first);
        return refilled(entry.second, limit, now).tokens == limit.capacity;
    });
}
// [/snippet:drop-full]

std::chrono::milliseconds RateLimiter::time_until_a_bucket_is_full(std::int64_t now) const {
    // Called only when the table is full and none of its buckets are, so
    // there is at least one bucket and every wait is above zero.
    std::chrono::milliseconds soonest = std::chrono::milliseconds::max();
    for (const auto& entry : buckets_) {
        // entry.first is the client key, entry.second its bucket.
        const Limit& limit = limit_for(entry.first);
        const Bucket current = refilled(entry.second, limit, now);
        soonest = std::min(soonest, time_until(current, limit, limit.capacity));
    }
    return soonest;
}

}  // namespace ratelimit
