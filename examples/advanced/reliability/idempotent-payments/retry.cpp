#include "retry.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace pay {

// [snippet:backoff]
// Starts at first_delay and doubles once for each earlier retry, stopping
// at max_delay. For retry 1 the loop does not run at all (i = 1 is not
// below 1), so the answer is first_delay. The loop also stops as soon as
// the cap is reached, so a huge retry number costs no extra work.
std::chrono::milliseconds backoff_limit(const RetryPolicy& policy, int retry) {
    std::chrono::milliseconds limit = policy.first_delay;
    for (int i = 1; i < retry && limit < policy.max_delay; ++i) {
        // never doubles past max_delay, so it cannot overflow
        // If limit is already more than half the cap, doubling would pass
        // the cap (or, for a huge cap, overflow), so jump to the cap instead.
        // Otherwise limit * 2 is at most max_delay, which always fits.
        limit = limit > policy.max_delay / 2 ? policy.max_delay : limit * 2;
    }
    // Normally limit is already at most max_delay. This also covers a policy
    // whose first_delay is above its max_delay, which this free function
    // can be given even though the charger's constructor refuses one.
    return std::min(limit, policy.max_delay);
}
// [/snippet:backoff]

RetryingCharger::RetryingCharger(PaymentGateway& gateway, RetryPolicy policy, Sleeper& sleeper,
                                 std::function<double()> random_fraction)
    : gateway_(&gateway), policy_(policy), sleeper_(&sleeper), random_fraction_(std::move(random_fraction)) {
    if (policy_.max_attempts < 1 || policy_.first_delay.count() < 0 ||
                policy_.max_delay < policy_.first_delay || policy_.max_delay > std::chrono::hours{24}) {
        throw std::invalid_argument("retry policy needs an attempt and ordered delays of at most a day");
    }
    // An empty std::function converts to false; calling one would throw.
    if (!random_fraction_) {
        throw std::invalid_argument("retry needs a source of random fractions");
    }
}

// [snippet:charge]
// Try, and if the outcome is unknown, wait and try again with the very
// same request, up to max_attempts tries in all. Returns the first answer
// (charged or declined). Throws std::invalid_argument for a request with
// no key, before any call; rethrows the last TransientFailure when every
// attempt failed; lets KeyReused and anything else through at once.
Receipt RetryingCharger::charge(const ChargeRequest& request) {
    if (request.idempotency_key.empty()) {
        throw std::invalid_argument("a charge that may be retried needs an idempotency key");
    }
    // No condition between the two semicolons: the loop runs until a
    // `return` (an answer) or a `throw` (give up) leaves the function.
    for (int attempt = 1;; ++attempt) {
        // Only TransientFailure is caught; KeyReused and every other
        // exception leave the loop unretried.
        try {
            return gateway_->charge(request);  // a decline is an answer: not retried
        } catch (const TransientFailure&) {
            if (attempt >= policy_.max_attempts) {
                // A bare `throw;` rethrows the exception being handled, the
                // gateway's own TransientFailure with its message.
                throw;  // still unknown; the caller must not assume either outcome
            }
        }
        // Only reached after a TransientFailure with attempts left. The
        // attempt that just failed has the same number as the retry about to
        // happen: after attempt 1 fails, retry 1 waits up to first_delay.
        const std::chrono::milliseconds limit = backoff_limit(policy_, attempt);
        const double raw = random_fraction_();
        // Clamp to [0, 1]: below 0 becomes 0, above 1 becomes 1. Any
        // comparison with NaN is false, so NaN takes the `: 0.0` branch.
        const double fraction = raw >= 0.0 ? std::min(raw, 1.0) : 0.0;  // a NaN becomes 0
        // limit * fraction is a duration counted in fractional milliseconds;
        // duration_cast turns it back into whole milliseconds, dropping the
        // fraction (it rounds toward zero). The constructor's one-day cap
        // keeps the numbers far from any overflow.
        sleeper_->sleep_for(std::chrono::duration_cast<std::chrono::milliseconds>(limit * fraction));
    }
}
// [/snippet:charge]

}  // namespace pay
