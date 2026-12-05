#include "checkout.hpp"

#include <string>

// [snippet:checkout-impl]
// The client: it only turns a ChargeResult into words for the customer.
// It sees no vendor type, code, or exception. Any exception from charge
// (such as std::invalid_argument for a zero amount) passes through to
// the caller.
std::string pay_for_order(const ChargeRequest& request, PaymentGateway& gateway) {
    // A virtual call: through the PaymentGateway&, this runs the charge of
    // whichever gateway was passed in, OldPayGateway in main or a fake in
    // the tests.
    const ChargeResult result = gateway.charge(request);
    const std::string order = "order " + request.order_id + ": ";
    // One case per ChargeStatus, with no `default`, so the compiler warns
    // if a status is added and not handled here.
    switch (result.status) {
    case ChargeStatus::approved:
        return order + "paid " + display_amount(request.amount_cents, request.currency) +
               ", reference " + result.reference;
    case ChargeStatus::declined:
        return order + "declined (" + result.reason + ")";
    case ChargeStatus::try_again_later:
        return order + "not charged yet, will retry (" + result.reason + ")";
    }
    // Reached only by a status outside the enum (possible with a cast);
    // without it, the function could end without returning a value.
    return order + "unknown result";
}
// [/snippet:checkout-impl]
