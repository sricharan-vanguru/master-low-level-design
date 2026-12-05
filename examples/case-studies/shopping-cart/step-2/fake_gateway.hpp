#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <string>

#include "payment.hpp"

namespace shop {

// [snippet:fake-gateway]
// A payment provider in memory that keeps the PaymentGateway contract,
// and can be told to decline a customer or to fail the next call.
class FakeGateway final : public PaymentGateway {
public:
    // Throws std::invalid_argument for an amount that is not positive: the
    // shop never charges zero, so that would be a bug in the caller.
    [[nodiscard]] ChargeReply charge(const std::string& key, const CustomerId& customer, Money amount) override;

    // Every charge for this customer is declined from now on.
    void decline(const CustomerId& customer) { declined_.insert(customer); }
    // The next charge answers unavailable. applied: the provider charged
    // the card first, and the answer was lost on the way back. Not
    // applied: the request never arrived.
    void fail_next(bool applied = false) { failure_ = applied; }

    // What the customer's card has been charged, in all.
    [[nodiscard]] Money charged(const CustomerId& customer) const;
    // How many charges were approved: one per key, however often it was sent.
    [[nodiscard]] std::size_t approved() const noexcept { return approved_; }
    // How many times charge was called.
    [[nodiscard]] std::size_t calls() const noexcept { return calls_; }

private:
    // The first charge under a key, kept so that a repeat gets the same
    // answer.
    struct Record {
        CustomerId customer;
        Money amount;
        ChargeReply reply;
    };

    std::map<std::string, Record> by_key_;
    std::set<CustomerId> declined_;
    // The failure planned for the next call: empty for none, else the
    // applied flag that fail_next was given.
    std::optional<bool> failure_;
    std::size_t approved_ = 0;
    std::size_t calls_ = 0;
};
// [/snippet:fake-gateway]

}  // namespace shop
