#pragma once

#include "payments.hpp"

#include <deque>
#include <functional>
#include <initializer_list>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace pay {

// [snippet:provider]
// A stand-in for a payment provider, for the demo and the tests. It does
// the provider's half of idempotency: the first request with a key is
// carried out and its receipt stored under the key; a repeat with the same
// key gets the stored receipt, and no money moves. Faults can be scripted
// to imitate the network. Thread safety: not safe; one thread at a time.
// `final` means no class can derive from it in turn; `public PaymentGateway`
// means a FakeProvider can be passed wherever a PaymentGateway& is wanted.
class FakeProvider final : public PaymentGateway {
public:
    // What goes wrong on one call. The two faults differ in *when* they
    // strike, and that is the whole point: one before the work, one after.
    enum class Fault {
        none,
        unavailable,    // refuses the call before doing anything
        lose_response,  // does the work, then the reply is lost
    };

    // Charges above the limit are declined.
    // `explicit` stops a bare number from turning into a FakeProvider by
    // accident, for example when passed to a function that wants one.
    explicit FakeProvider(long long decline_above_cents);

    // Faults for the next calls, in order; calls after them succeed.
    // A new script replaces whatever was left of the old one. Written as
    // provider.script({Fault::lose_response, Fault::none}): the braces make
    // the std::initializer_list.
    void script(std::initializer_list<Fault> faults);

    // `override` asks the compiler to check that this really replaces
    // PaymentGateway::charge; a typo in the signature becomes an error.
    [[nodiscard]] Receipt charge(const ChargeRequest& request) override;

    // Every call counts, including ones that failed or were repeats.
    [[nodiscard]] int calls() const noexcept { return calls_; }
    // How many times money was really taken from the account.
    [[nodiscard]] int charges_to(std::string_view account) const;

private:
    // One idempotency record: what was asked, and what was answered. The
    // request is kept so a later call with the same key can be compared
    // with it.
    struct Stored {
        ChargeRequest request;
        Receipt receipt;
    };

    // Hands back the receipt, or throws TransientFailure if this call's
    // fault is lose_response: the work is done, but the caller never hears.
    Receipt reply(Receipt receipt, Fault fault) const;

    // Scripted faults, used from the front: one per call, until empty.
    std::deque<Fault> faults_;
    // std::less<> (with empty angle brackets) is a "transparent" comparison:
    // find() can then take a std::string_view directly, without first
    // building a std::string from it.
    std::map<std::string, Stored, std::less<>> by_key_;  // the idempotency records
    // Per account, the amount of every real charge, so charges_to can
    // count them.
    std::map<std::string, std::vector<long long>, std::less<>> taken_;
    long long decline_above_;
    int calls_ = 0;
    int next_id_ = 1;  // the number for the next charge id: "ch-1", "ch-2", ...
};
// [/snippet:provider]

}  // namespace pay
