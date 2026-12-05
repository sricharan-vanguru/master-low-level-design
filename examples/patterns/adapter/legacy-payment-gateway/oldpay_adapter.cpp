#include "oldpay_adapter.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>

namespace oldpay_conversions {

// [snippet:conversions-impl]
// Cents to OldPay's text: 1234 -> "12.34", 5 -> "0.05", 100000 ->
// "1000.00". Only whole-number arithmetic, so no rounding can creep in.
// Throws std::invalid_argument for zero or less: charging nothing, or a
// negative amount, is a bug in the shop, not something to send the vendor.
std::string to_vendor_amount(std::int64_t cents) {
    if (cents <= 0) {
        throw std::invalid_argument{"a charge must be for more than zero"};
    }
    // `%` is the remainder: the cents left over after whole units (34 for
    // 1234), and `/` on integers drops the fraction (12 for 1234).
    const std::int64_t part = cents % 100;
    // A remainder under 10 needs a leading zero: 5 cents is ".05", not ".5".
    // `?:` picks ".0" or "." to go between the two numbers.
    return std::to_string(cents / 100) + (part < 10 ? ".0" : ".") + std::to_string(part);
}

// The shop's Currency to OldPay's ISO 4217 number. The switch lists every
// Currency and has no `default`, so with -Wall the compiler warns if a
// new currency is added to the enum and forgotten here. The throw after
// the switch is reached only by a value outside the enum (possible with
// a cast); it never sends a wrong number to the vendor.
int to_vendor_currency(Currency currency) {
    switch (currency) {
    case Currency::eur:
        return 978;
    case Currency::usd:
        return 840;
    case Currency::gbp:
        return 826;
    }
    throw std::invalid_argument{"unknown currency"};
}

// OldPay's Response to the shop's ChargeResult. Each `return {a, b, c}`
// builds a ChargeResult from its three fields in order: status,
// reference, reason. Only code 0 is a payment; only code 91 is worth
// trying again; any other code, including ones OldPay adds later, falls
// to `default` and is a decline that keeps the number for support staff.
ChargeResult from_vendor(const oldpay::Response& response) {
    switch (response.code) {
    case 0:
        // Approved: keep the vendor's reference, so the payment can be
        // found again; the reason is left empty.
        return {ChargeStatus::approved, response.reference, ""};
    case 51:
        return {ChargeStatus::declined, "", "insufficient funds"};
    case 54:
        return {ChargeStatus::declined, "", "card expired"};
    case 91:
        return {ChargeStatus::try_again_later, "", "card issuer unavailable"};
    default:
        return {ChargeStatus::declined, "",
                "declined by the payment service, code " + std::to_string(response.code)};
    }
}
// [/snippet:conversions-impl]

}  // namespace oldpay_conversions

// [snippet:charge]
// The adapter's one job, in three steps: translate the request into
// OldPay's terms, call the vendor, translate the answer back.
ChargeResult OldPayGateway::charge(const ChargeRequest& request) {
    // Lets this function write to_vendor_amount instead of
    // oldpay_conversions::to_vendor_amount. It applies inside charge only.
    using namespace oldpay_conversions;
    // Step 1: convert first, outside the try. A zero amount throws
    // std::invalid_argument here, before the vendor is called, and that
    // exception is not caught below: it goes on to the caller.
    const std::string amount = to_vendor_amount(request.amount_cents);
    const int currency = to_vendor_currency(request.currency);
    try {
        // Steps 2 and 3 in one line: terminal_-> calls through the pointer
        // to the borrowed Terminal, and its Response goes straight into
        // from_vendor, whose ChargeResult is returned.
        return from_vendor(terminal_->authorize(request.card_token, amount, currency));
    } catch (const oldpay::LinkDown& error) {
        // Only LinkDown is caught, by type. Any other exception still
        // reaches the caller, so a real bug is not hidden as "try later".
        // The vendor's exception stops here; callers see the shop's terms.
        return {ChargeStatus::try_again_later, "", "payment service unreachable: " + error.detail};
    }
}
// [/snippet:charge]
