#pragma once

#include "oldpay.hpp"
#include "payments.hpp"

// [snippet:adapter]
// Lets the shop charge cards through OldPay's Terminal, using the shop's
// own PaymentGateway interface. This is the adapter: on the outside it is
// a PaymentGateway (it inherits from it); on the inside it holds a
// Terminal and translates each call into the vendor's terms and back.
// `final` means no class can derive from it in turn.
class OldPayGateway final : public PaymentGateway {
public:
    // Borrows the terminal, which must outlive this object. The adapter
    // does not own or create the Terminal: the caller makes one and passes
    // it in by reference, and the adapter keeps its address. Taking a
    // non-const reference (not a pointer) means a null terminal cannot be
    // passed, and a temporary such as oldpay::Terminal{"x"} is refused by
    // the compiler. `explicit` stops a Terminal from silently turning into
    // an OldPayGateway.
    explicit OldPayGateway(oldpay::Terminal& terminal) : terminal_{&terminal} {}

    // Translates the request, calls the vendor, and translates the answer.
    // Throws std::invalid_argument for an amount of zero or less, before
    // calling the vendor. `override` asks the compiler to check that this
    // really replaces PaymentGateway::charge.
    ChargeResult charge(const ChargeRequest& request) override;

private:
    // The borrowed terminal. A pointer rather than a reference member, so
    // an OldPayGateway can still be assigned; it never deletes the terminal.
    oldpay::Terminal* terminal_;
};
// [/snippet:adapter]

// [snippet:conversions]
// The three translations the adapter makes, one for each way the shop's
// terms and OldPay's differ. Exposed for tests; the shop's other code
// never calls them.
namespace oldpay_conversions {
// Throws std::invalid_argument for an amount of zero or less.
std::string to_vendor_amount(std::int64_t cents);  // 1234 -> "12.34"
int to_vendor_currency(Currency currency);         // Currency::eur -> 978
// A vendor code becomes approved, declined, or try_again_later, with a
// reason a customer can read: code 54 -> declined, "card expired".
ChargeResult from_vendor(const oldpay::Response& response);
}  // namespace oldpay_conversions
// [/snippet:conversions]
