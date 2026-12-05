#pragma once

#include "payments.hpp"

#include <chrono>
#include <functional>

namespace pay {

// [snippet:policy]
// How hard to try. A plain struct with defaults, so RetryPolicy{} means
// "4 attempts, waits starting at 100 ms and capped at 2 seconds", and
// RetryPolicy{4, 5ms, 40ms} fills the three fields in order.
// std::chrono::milliseconds is a duration type: the unit is part of the
// type, so a number of seconds cannot be passed by mistake as milliseconds.
struct RetryPolicy {
    int max_attempts = 4;  // including the first
    std::chrono::milliseconds first_delay{100};
    std::chrono::milliseconds max_delay{2000};
};

// The longest wait before retry number `retry` (1 for the first retry):
// first_delay, doubled for each retry before it, but never above max_delay.
// With the defaults: 100, 200, 400, 800, 1600, 2000, 2000, ... ms.
[[nodiscard]] std::chrono::milliseconds backoff_limit(const RetryPolicy& policy, int retry);
// [/snippet:policy]

// [snippet:sleeper]
// Waiting, behind an interface, so that tests can record the waits
// instead of sleeping through them.
// The program passes a Sleeper that really sleeps; the tests pass one
// that only writes each delay down. The charger cannot tell the
// difference, which is what makes it testable without waiting.
class Sleeper {
public:
    virtual ~Sleeper() = default;
    virtual void sleep_for(std::chrono::milliseconds delay) = 0;

protected:
    // Protected, as in PaymentGateway: only derived classes may construct
    // or copy the base part, so a Sleeper cannot be sliced by a copy.
    Sleeper() = default;
    Sleeper(const Sleeper&) = default;
    Sleeper& operator=(const Sleeper&) = default;
};
// [/snippet:sleeper]

// [snippet:charger]
// Charges through a gateway, and retries only failures whose outcome is
// unknown, always with the same request, so with the same idempotency key.
// Between attempts it waits a random time between zero and the backoff
// limit ("full jitter"), so that many clients that failed together do not
// all retry at the same moment.
//
// Thread safety: not safe. Lifetime: the gateway and the sleeper must
// outlive the charger.
class RetryingCharger {
public:
    // random_fraction returns a value in [0, 1]. Throws std::invalid_argument
    // for a policy with no attempts or with delays that make no sense
    // (negative, out of order, or over a day), and for an empty
    // random_fraction.
    // std::function<double()> holds any callable that takes nothing and
    // returns a double: a lambda over a random engine in the program, or a
    // plain function that always returns 0.5 in the tests. The policy is
    // taken by value: the charger keeps its own copy.
    RetryingCharger(PaymentGateway& gateway, RetryPolicy policy, Sleeper& sleeper,
                    std::function<double()> random_fraction);

    // Throws std::invalid_argument for a request without an idempotency
    // key: retrying such a request could charge twice. Rethrows the last
    // TransientFailure when every attempt has failed; the outcome is then
    // unknown, and the caller may ask again later with the same request.
    // KeyReused, and any other exception from the gateway, passes straight
    // through on the attempt that throws it, with no retry after it.
    [[nodiscard]] Receipt charge(const ChargeRequest& request);

private:
    // Not owned: these point at objects that the caller keeps alive. They
    // are pointers rather than references so that the charger can still be
    // assigned; the constructor takes references, so neither is ever null.
    PaymentGateway* gateway_;
    RetryPolicy policy_;
    Sleeper* sleeper_;
    std::function<double()> random_fraction_;
};
// [/snippet:charger]

}  // namespace pay
