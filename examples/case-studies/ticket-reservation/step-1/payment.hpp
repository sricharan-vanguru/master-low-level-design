#pragma once

#include <cstddef>
#include <functional>
#include <mutex>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "booking.hpp"

namespace tickets {

// [snippet:gateway]
// The outside payment service. It is slow (a network call) and can say no,
// which is why BookingService never calls it while holding a show's lock.
struct PaymentResult {
    bool approved = false;
    std::string reference;  // the gateway's id for the charge; empty if declined
};

class PaymentGateway {
public:
    virtual ~PaymentGateway() = default;
    // key is the confirm request id. A real gateway uses it to spot a
    // retried charge and not take the money twice. Called from many threads
    // at once, so an implementation must be thread-safe.
    virtual PaymentResult charge(const RequestId& key, Cents amount, const std::string& card) = 0;
    virtual void refund(const std::string& reference) = 0;

protected:
    PaymentGateway() = default;
    PaymentGateway(const PaymentGateway&) = default;
    PaymentGateway& operator=(const PaymentGateway&) = default;
};
// [/snippet:gateway]

// [snippet:fake-gateway]
// A stub for tests and the demo. It approves every card except those passed
// to decline, and records each charge and refund so a test can count them.
// during_charge, if set, runs inside charge before the charge is recorded:
// it stands for the time the real network call takes, and a test uses it to
// move the clock or act as another customer while a payment is in flight.
class FakePaymentGateway final : public PaymentGateway {
public:
    struct Charge {
        RequestId key;
        Cents amount = 0;
        std::string card;
    };

    // Setup only: call these before any thread uses the gateway.
    void decline(std::string card) { declined_.insert(std::move(card)); }
    void during_charge(std::function<void()> hook) { hook_ = std::move(hook); }

    PaymentResult charge(const RequestId& key, Cents amount, const std::string& card) override {
        // The hook runs without the fake's own lock, so it may call back
        // into the booking service, and even into charge, without deadlock.
        // One call it must not make on this thread: a confirm with the same
        // request id, which would wait for this very payment for good.
        if (hook_) hook_();
        const std::lock_guard lock(mutex_);
        charges_.push_back({key, amount, card});
        if (declined_.contains(card)) return {false, ""};
        return {true, "pay-" + std::to_string(charges_.size())};
    }

    void refund(const std::string& reference) override {
        const std::lock_guard lock(mutex_);
        refunds_.push_back(reference);
    }

    // Copies, taken under the lock, so a test can read them while other
    // threads may still be charging.
    [[nodiscard]] std::vector<Charge> charges() const {
        const std::lock_guard lock(mutex_);
        return charges_;
    }
    [[nodiscard]] std::vector<std::string> refunds() const {
        const std::lock_guard lock(mutex_);
        return refunds_;
    }

private:
    std::set<std::string> declined_;
    std::function<void()> hook_;
    mutable std::mutex mutex_;  // guards charges_ and refunds_
    std::vector<Charge> charges_;
    std::vector<std::string> refunds_;
};
// [/snippet:fake-gateway]

}  // namespace tickets
