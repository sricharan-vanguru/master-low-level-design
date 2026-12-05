#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

#include "bucket.hpp"
#include "clock.hpp"

namespace ratelimit {

// [snippet:decision]
// What try_acquire decided.
//   allowed           the request may go ahead; one token was spent
//   no_tokens         this client has used its burst; try again later
//   too_many_clients  this is a new client and the limiter already tracks
//                     as many clients as it may, none of them idle
enum class Verdict { allowed, no_tokens, too_many_clients };

[[nodiscard]] std::string_view to_string(Verdict verdict);

// The answer to one request. A plain value: the caller can copy it, log
// it, or turn it into an HTTP 429 with a Retry-After header.
struct Decision {
    Verdict verdict = Verdict::allowed;
    // Tokens this client has left after this call. 0 when refused.
    std::int64_t remaining = 0;
    // 0 when allowed. When refused: how long until a retry can succeed,
    // if nobody else uses the limiter meanwhile. For no_tokens, the time
    // until this client's next token; for too_many_clients, the time
    // until the soonest of the tracked clients' buckets is full again and
    // so can be dropped. It is a hint: other requests in between can use the token
    // or the slot first.
    std::chrono::milliseconds retry_after{0};

    [[nodiscard]] bool allowed() const { return verdict == Verdict::allowed; }
};
// [/snippet:decision]

// [snippet:tiers]
// Step 2: the tiers, by name, for example {"free", {5, 1}} and
// {"paid", {20, 10}}. Fixed when the limiter is built; what changes at run
// time is which tier each client is on. std::map, so tiers are listed in
// name order; std::less<> lets find() take a string_view without first
// building a std::string.
using TierTable = std::map<std::string, Limit, std::less<>>;
// [/snippet:tiers]

// [snippet:limiter]
// A token-bucket rate limiter for one process: every client key gets its
// own bucket, with the Limit of the client's tier. A client nobody has
// assigned is on the default tier.
//
// Buckets are brought up to date lazily: only when their client makes a
// request, changes tier, or someone asks how many tokens it has. There is
// no timer and no background thread, and a client that is not calling
// costs nothing.
//
// At most max_clients buckets are kept. When a new client arrives and the
// table is full, every bucket that is full by now is dropped first: a full
// bucket is exactly what a new client gets, so dropping it changes no
// later answer. If every tracked client still has tokens to earn back, the
// new client is refused with too_many_clients. The limiter refuses rather
// than drop a bucket that is not full, because the dropped client would
// come back to a full bucket and get a second burst.
//
// Changing tier (set_tier) first brings the client's bucket up to date at
// the old tier's rate, then applies with_limit: the client keeps what it
// has used, so its burst is never more than its capacity (see
// bucket.hpp). Tier assignments are kept apart from the buckets, in
// tiers_of_, and are never dropped: they are settings, not counters, and
// cannot be rebuilt the way a full bucket can.
//
// What made this change cheap or expensive (step 1 decisions):
//   cheap      Lazy refill: there is no timer to re-time. A tier change is
//              one bucket, settled at the old rate and converted, under
//              the lock every request already takes.
//   cheap      Dropping only full buckets, with "a full bucket is a fresh
//              one": with_limit keeps full buckets full, so dropping them
//              is still harmless, as long as the tier lives outside them.
//   expensive  Step 1 had one Limit for the whole limiter, read by four
//              member functions. Each now asks limit_for(key), and the
//              sweep that drops full buckets looks up a tier per bucket.
//
// Thread safety: safe. Any member may be called from any number of
// threads at once. One mutex, mutex_, protects buckets_ and tiers_of_
// together, because a bucket's numbers mean something only with its
// client's tier: a request and a tier change for the same client are
// each one step, and each sees the other entirely before or entirely
// after. tiers_, default_tier_, max_clients_, and clock_ are set in the
// constructor and never change, so they are read without the lock. The
// clock is read with the lock held, so each bucket sees time only go
// forward; the clock itself must be safe to read from several threads.
//
// Ownership: the limiter owns its buckets, tiers, and assignments. It does
// not own the clock; the caller must keep the clock alive for as long as
// the limiter.
class RateLimiter {
public:
    // Throws std::invalid_argument if tiers is empty, if any tier's Limit
    // is refused by validate(), if default_tier is not one of the tiers, or
    // for max_clients of 0.
    RateLimiter(TierTable tiers, std::string default_tier, std::size_t max_clients,
                const Clock& clock);

    // A mutex can be neither copied nor moved, and two limiters sharing
    // buckets would make no sense, so the limiter cannot be copied either.
    RateLimiter(const RateLimiter&) = delete;
    RateLimiter& operator=(const RateLimiter&) = delete;

    // Asks for one token for `key`. Spends one and says allowed, or says
    // why not and how long to wait. A refused request spends nothing and
    // does not lose the part-earned token.
    [[nodiscard]] Decision try_acquire(const std::string& key);

    // Puts `key` on `tier` from now on. Returns false, and changes nothing,
    // if there is no such tier. A client that is not tracked just has its
    // tier recorded; its first request gets a full bucket of that tier.
    // Setting the tier a client is already on changes nothing.
    [[nodiscard]] bool set_tier(const std::string& key, std::string_view tier);

    // The name of the tier `key` is on (the default tier if never set).
    [[nodiscard]] std::string tier_of(const std::string& key) const;

    // How many tokens `key` would have now, without spending one or
    // changing anything; below zero if it owes tokens after a downgrade;
    // nullopt if the key is not tracked (a new client would get a full
    // bucket).
    [[nodiscard]] std::optional<std::int64_t> tokens(const std::string& key) const;

    [[nodiscard]] std::size_t tracked_clients() const;

private:
    // All three need mutex_ held by the caller.
    [[nodiscard]] const Limit& limit_for(const std::string& key) const;
    void drop_full_buckets(std::int64_t now);
    [[nodiscard]] std::chrono::milliseconds time_until_a_bucket_is_full(std::int64_t now) const;

    const TierTable tiers_;
    const std::string default_tier_;
    const std::size_t max_clients_;
    const Clock* clock_;  // not owned; never null

    // `mutable` so that the const members can lock it: locking does not
    // change what the limiter holds.
    mutable std::mutex mutex_;
    std::unordered_map<std::string, Bucket> buckets_;  // guarded by mutex_
    // Client key to tier name, only for clients not on the default tier.
    std::unordered_map<std::string, std::string> tiers_of_;  // guarded by mutex_
};
// [/snippet:limiter]

}  // namespace ratelimit
