#pragma once

#include <stdexcept>
#include <string>

namespace pay {

// [snippet:types]
// One payment the shop wants to make. The idempotency key names the
// intent ("pay for order 1042"), not one attempt: every retry of this
// payment sends the same key, and no other payment ever uses it.
struct ChargeRequest {
    std::string idempotency_key;  // empty: the provider treats every call as new
    std::string account;
    // Money as a whole number of cents (4200 is 42.00), never a double:
    // integers add and compare exactly, with no rounding surprises.
    long long amount_cents = 0;

    // `= default` asks the compiler to write ==, comparing the members in
    // order: two requests are equal when key, account, and amount all are.
    // The provider uses it to tell "the same request again" from "the same
    // key with a different request". `friend` lets it be written inside the
    // struct while still being an ordinary two-argument function.
    friend bool operator==(const ChargeRequest&, const ChargeRequest&) = default;
};

// The two normal answers a provider can give.
enum class Outcome { charged, declined };

// The provider's answer. A decline is an answer, not a failure.
// charge_id names the charge the provider made ("ch-3"); a repeat of the
// same key gets back the same charge_id, which is how a caller can see that
// no second charge happened.
struct Receipt {
    std::string charge_id;
    Outcome outcome = Outcome::charged;

    friend bool operator==(const Receipt&, const Receipt&) = default;
};

// No answer arrived: a timeout, a dropped connection, "try again later".
// The charge may or may not have happened, and a later try may succeed.
// It derives from std::runtime_error, the standard base for failures that
// come from the world outside the program. The `using` line inherits the
// base's constructors, so TransientFailure("timed out") works with no
// constructor written here; what() then returns that message.
struct TransientFailure : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// The key was already used for a different request: a bug in the caller,
// which trying again cannot fix. std::logic_error is the standard base for
// "the program broke a rule", which is why it is a different family from
// TransientFailure: code that retries catches only TransientFailure.
struct KeyReused : std::logic_error {
    using std::logic_error::logic_error;
};
// [/snippet:types]

// [snippet:gateway]
// What the shop needs from a payment provider, from the shop's side.
// It is an interface: an abstract class with one pure virtual function.
// The retrying charger talks only to this type, so the demo and the tests
// can plug in a stub (FakeProvider) where a real program would plug in a
// network client.
class PaymentGateway {
public:
    // Virtual, so that destroying a provider through a PaymentGateway
    // pointer or reference runs the derived class's destructor too.
    virtual ~PaymentGateway() = default;

    // Returns a receipt, for a decline too. Throws TransientFailure when
    // the outcome is unknown, and KeyReused when the key was sent before
    // with a different request.
    // `= 0` makes it pure virtual: every concrete provider must write it,
    // and no plain PaymentGateway object can be made.
    [[nodiscard]] virtual Receipt charge(const ChargeRequest& request) = 0;

protected:
    // Protected, not public: only derived classes can construct, copy, or
    // assign the base part. Outside code cannot copy a provider through a
    // PaymentGateway reference, which would copy only the base part (the
    // "slicing" mistake).
    PaymentGateway() = default;
    PaymentGateway(const PaymentGateway&) = default;
    PaymentGateway& operator=(const PaymentGateway&) = default;
};
// [/snippet:gateway]

}  // namespace pay
