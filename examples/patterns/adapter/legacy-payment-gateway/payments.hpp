#pragma once

#include <cstdint>
#include <string>

// The shop's own view of taking a payment. It names what the shop needs,
// in the shop's terms, and nothing about any vendor.

// [snippet:payments]
// The currencies the shop sells in. An enum class, so a currency can only
// be one of these three names, never a stray number or string.
enum class Currency { eur, usd, gbp };

// Everything the shop knows about one payment it wants to take. A plain
// struct with public fields: it is data passed from the checkout to a
// gateway, with no rules of its own to protect.
struct ChargeRequest {
    std::string order_id;
    std::string card_token;  // from the card form; the shop never sees card numbers
    // The amount in whole cents (1234 means 12.34), as a 64-bit integer.
    // Whole numbers keep money exact; a double could not hold 0.10 exactly.
    std::int64_t amount_cents = 0;
    Currency currency = Currency::eur;
};

// The three outcomes the shop cares about. try_again_later means "nothing
// was charged, but the same request may work later", which the checkout
// tells the customer differently from a decline.
enum class ChargeStatus { approved, declined, try_again_later };

// What a gateway reports back, in the shop's terms: no vendor codes. The
// status starts as declined, so a result made without setting it can
// never read as "paid".
struct ChargeResult {
    ChargeStatus status = ChargeStatus::declined;
    std::string reference;  // set when approved
    std::string reason;     // set when not approved, in words a customer can read

    // `= default` asks the compiler to write ==, comparing the three fields
    // in order. The tests use it to compare a whole result in one check.
    friend bool operator==(const ChargeResult&, const ChargeResult&) = default;
};
// [/snippet:payments]

// [snippet:gateway]
// What the shop needs from any payment service. This is the "target"
// interface: the shape the shop's code wants. It is an abstract class
// (an interface), so code holds a PaymentGateway& and never knows which
// vendor is behind it.
class PaymentGateway {
public:
    // Virtual, so destroying a gateway through a PaymentGateway pointer
    // also runs the derived class's destructor.
    virtual ~PaymentGateway() = default;
    // Takes one payment and reports the outcome. `= 0` makes it pure
    // virtual: every concrete gateway must write its own charge, and
    // PaymentGateway itself cannot be created.
    virtual ChargeResult charge(const ChargeRequest& request) = 0;

protected:
    // Protected, so only derived classes can use them. That stops
    // `gateway_a = gateway_b` through two PaymentGateway references, which
    // would copy only the base part and none of the derived class's data.
    PaymentGateway() = default;
    PaymentGateway(const PaymentGateway&) = default;
    PaymentGateway& operator=(const PaymentGateway&) = default;
};
// [/snippet:gateway]

// "12.34 EUR", for messages to customers. Throws for a negative amount.
std::string display_amount(std::int64_t cents, Currency currency);
