#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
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

// [snippet:limiter]
// A token-bucket rate limiter for one process: every client key gets its
// own bucket with the same Limit.
//
// Buckets are brought up to date lazily: only when their client makes a
// request (or someone asks how many tokens it has). There is no timer and
// no background thread, and a client that is not calling costs nothing.
//
// At most max_clients buckets are kept. When a new client arrives and the
// table is full, every bucket that is full by now is dropped first: a full
// bucket is exactly what a new client gets, so dropping it changes no
// later answer. If every tracked client still has tokens to earn back, the
// new client is refused with too_many_clients. The limiter refuses rather
// than drop a bucket that is not full, because the dropped client would
// come back to a full bucket and get a second burst: the limit would
// leak for exactly the clients that are using it hardest.
//
// Thread safety: safe. Any member may be called from any number of
// threads at once. One mutex, mutex_, protects buckets_: every bucket's
// numbers and which keys are in the table. Each public member holds it for
// the whole call, so "refill, check, spend" is one step that no other
// thread can see half done. limit_, max_clients_, and clock_ are set in
// the constructor and never change, so they are read without the lock.
// The clock is read with the lock held, so each bucket sees time only go
// forward; the clock itself must be safe to read from several threads.
//
// Ownership: the limiter owns its buckets. It does not own the clock; the
// caller must keep the clock alive for as long as the limiter.
class RateLimiter {
public:
    // Throws std::invalid_argument for a Limit that validate() refuses or
    // for max_clients of 0.
    RateLimiter(Limit limit, std::size_t max_clients, const Clock& clock);

    // A mutex can be neither copied nor moved, and two limiters sharing
    // buckets would make no sense, so the limiter cannot be copied either.
    RateLimiter(const RateLimiter&) = delete;
    RateLimiter& operator=(const RateLimiter&) = delete;

    // Asks for one token for `key`. Spends one and says allowed, or says
    // why not and how long to wait. A refused request spends nothing and
    // does not lose the part-earned token.
    [[nodiscard]] Decision try_acquire(const std::string& key);

    // How many tokens `key` would have now, without spending one or
    // changing anything; nullopt if the key is not tracked (a new client
    // would get a full bucket).
    [[nodiscard]] std::optional<std::int64_t> tokens(const std::string& key) const;

    [[nodiscard]] std::size_t tracked_clients() const;

private:
    // Both need mutex_ held by the caller.
    void drop_full_buckets(std::int64_t now);
    [[nodiscard]] std::chrono::milliseconds time_until_a_bucket_is_full(std::int64_t now) const;

    const Limit limit_;
    const std::size_t max_clients_;
    const Clock* clock_;  // not owned; never null

    // `mutable` so that the const members tokens() and tracked_clients()
    // can lock it: locking does not change what the limiter holds.
    mutable std::mutex mutex_;
    std::unordered_map<std::string, Bucket> buckets_;  // guarded by mutex_
};
// [/snippet:limiter]

}  // namespace ratelimit
