#pragma once

#include "quote.hpp"

namespace shipping {

// [snippet:service]
// The use case. It holds references to its ports, so whoever creates it
// (the composition root) must keep the carrier, clock, and events alive
// for as long as the service is used. It keeps no other state, so one
// service can be called from several threads if its ports allow it.
class QuoteService {
public:
    // The business rules: the heaviest parcel accepted (the ' only groups
    // digits, so this is 30000), and a fee added to every carrier price.
    static constexpr int max_weight_grams = 30'000;
    static constexpr long long handling_fee_cents = 99;

    // Stores the three references; it copies nothing and owns nothing.
    QuoteService(CarrierRates& rates, const Clock& clock, QuoteEvents& events) noexcept
        : rates_(rates), clock_(clock), events_(events) {}

    // Checks the weight, asks the carrier if it is valid, reports the
    // result through the events port, and returns it. Expected failures
    // come back as a QuoteFailure; only an exception other than
    // CarrierUnavailable escapes.
    QuoteResult quote(const QuoteRequest& request);

private:
    // The carrier call and its two events, separated out so quote() reads
    // as "check, ask, report".
    QuoteResult ask_carrier(const QuoteRequest& request);

    // References, not copies or owning pointers: the service uses objects
    // that someone else created and keeps alive.
    CarrierRates& rates_;
    const Clock& clock_;
    QuoteEvents& events_;
};
// [/snippet:service]

}  // namespace shipping
