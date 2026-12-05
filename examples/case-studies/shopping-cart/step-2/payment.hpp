#pragma once

#include <string>

#include "ids.hpp"
#include "money.hpp"

namespace shop {

// [snippet:payment]
// Every answer the provider can give to a charge.
enum class ChargeStatus {
    approved,
    declined,     // the card issuer said no: final for this key
    unavailable,  // no answer: the charge may or may not have happened
    conflict,     // this key was used before for another customer or amount
};

// The whole answer. The default, unavailable, is the safe guess when
// nothing came back.
struct ChargeReply {
    ChargeStatus status = ChargeStatus::unavailable;
    std::string reason;  // for declined: what to tell the customer
};

// The payment provider, seen from the shop. An interface because it is
// another company's service across a network: a test needs a fake, and
// production needs an adapter for the provider's SDK.
//
// Contract: charge is idempotent per key. A second charge with the same
// key, customer, and amount does not charge again; it returns the answer
// to the first. The same key with another customer or amount is a
// conflict. A failure the provider can report is a reply, not an
// exception; unavailable covers a timeout.
class PaymentGateway {
public:
    virtual ~PaymentGateway() = default;

    // = 0: pure virtual, so each implementation must write it. key is the
    // idempotency key; the shop passes the order id.
    [[nodiscard]] virtual ChargeReply charge(const std::string& key, const CustomerId& customer, Money amount) = 0;

protected:
    // Protected, as for Promotion: no one copies a bare PaymentGateway.
    PaymentGateway() = default;
    PaymentGateway(const PaymentGateway&) = default;
    PaymentGateway& operator=(const PaymentGateway&) = default;
};
// [/snippet:payment]

}  // namespace shop
