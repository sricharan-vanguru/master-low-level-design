#pragma once

#include <string>
#include <vector>

// A stand-in for a payment vendor's library. The real one would be a
// header and a compiled library from the vendor, which the shop cannot
// change. Its style is old on purpose: amounts as text, numeric
// currency and result codes, and an exception that is not a
// std::exception.
namespace oldpay {

// [snippet:vendor]
// The vendor's answer to one authorize() call: a number saying what
// happened, and, for an approved payment, a reference such as
// "OP-000001" that identifies the payment later. The shop has to know
// what each number means, which is exactly what the adapter will hide.
struct Response {
    int code = 0;           // 0 approved, 51 no funds, 54 expired card,
                            // 91 card issuer unavailable; any other code declines
                            // (this stub also returns 12, 13, and 14; see oldpay.cpp)
    std::string reference;  // set only when approved
};

// Thrown when the terminal cannot reach the vendor. Not a std::exception:
// it does not derive from std::exception, so a `catch (const
// std::exception&)` would let it fly past. Only a catch for
// oldpay::LinkDown itself (or catch (...)) stops it. `detail` says what
// went wrong, in the vendor's words.
struct LinkDown {
    std::string detail;
};

// The vendor's object for taking payments. The shop creates one, then
// calls authorize() once per payment. This is the class being adapted
// (the "adaptee"): it does the right job, but in the vendor's terms.
class Terminal {
public:
    // merchant_id: which shop is charging. The stub keeps it but does not
    // use it; a real terminal would send it to the vendor.
    explicit Terminal(std::string merchant_id);

    // Asks the vendor to take `amount` in `currency` from the card behind
    // `card_token`. Returns a Response with a code, or throws LinkDown
    // when the vendor cannot be reached.
    // amount: major units with exactly two decimals, such as "12.34".
    // currency: an ISO 4217 numeric code, such as 978 for euros.
    Response authorize(const std::string& card_token, const std::string& amount, int currency);

    // Only in this stub: every amount and currency it was given, so tests
    // can check what the shop sent. Public on purpose, so a test can read
    // it directly; each entry looks like "12.34 978".
    std::vector<std::string> log;

private:
    std::string merchant_id_;
    int next_reference_ = 1;  // the number in the next approval's reference
};
// [/snippet:vendor]

}  // namespace oldpay
