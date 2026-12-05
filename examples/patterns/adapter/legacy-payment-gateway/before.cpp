#include "before.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>

namespace before {

// [snippet:before-impl]
// The checkout with no adapter: one function that charges the order
// through OldPay and returns a message for the customer. It works, but it
// mixes the shop's job (the message) with the vendor's terms (text
// amounts, currency numbers, result codes, LinkDown). Throws
// std::invalid_argument for an amount of zero or less.
std::string pay_for_order(const ChargeRequest& request, oldpay::Terminal& terminal) {
    if (request.amount_cents <= 0) {
        throw std::invalid_argument{"a charge must be for more than zero"};
    }
    // Vendor detail 1: cents to text such as "12.34". `%` gives the cents
    // left over (34), `/` the whole units (12), and a remainder under 10
    // gets a leading zero, so 5 cents becomes "0.05".
    const std::int64_t part = request.amount_cents % 100;
    const std::string amount =
        std::to_string(request.amount_cents / 100) + (part < 10 ? ".0" : ".") + std::to_string(part);
    // Vendor detail 2: Currency to OldPay's number, as a chain of `?:`
    // ("if eur then 978, else if usd then 840, else 826"). The last branch
    // catches everything else, so a currency added to the enum later would
    // silently be sent as 826 (pounds), with no compiler warning.
    const int currency = request.currency == Currency::eur   ? 978
                         : request.currency == Currency::usd ? 840
                                                             : 826;
    const std::string order = "order " + request.order_id + ": ";
    // Declared before the try, so it is still in scope after the try ends.
    oldpay::Response response;
    try {
        response = terminal.authorize(request.card_token, amount, currency);
    } catch (const oldpay::LinkDown& error) {
        // Vendor detail 3: the vendor's own exception type, in the checkout.
        return order + "not charged yet, will retry (payment service unreachable: " +
               error.detail + ")";
    }
    // Vendor detail 4: OldPay's codes, each turned into words right here.
    // Any code not listed falls through to the last return, a decline.
    if (response.code == 0) {
        return order + "paid " + display_amount(request.amount_cents, request.currency) +
               ", reference " + response.reference;
    }
    if (response.code == 91) {
        return order + "not charged yet, will retry (card issuer unavailable)";
    }
    if (response.code == 51) {
        return order + "declined (insufficient funds)";
    }
    if (response.code == 54) {
        return order + "declined (card expired)";
    }
    return order + "declined (declined by the payment service, code " +
           std::to_string(response.code) + ")";
}
// [/snippet:before-impl]

}  // namespace before
