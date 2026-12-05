#include "quote_service.hpp"

namespace shipping {

// [snippet:service-impl]
// The use case. Reads the clock once at the start and once at the end, so
// the reported duration covers the whole request.
QuoteResult QuoteService::quote(const QuoteRequest& request) {
    const auto started = clock_.now();
    // Assume the weight is refused; only a weight from 1 to 30000 grams
    // replaces this with the carrier's answer.
    QuoteResult result = QuoteFailure::invalid_weight;
    if (request.weight_grams > 0 && request.weight_grams <= max_weight_grams) {
        result = ask_carrier(request);
    }
    // One event for every request that gets an answer, whatever it is: the
    // summary that logs, metrics, and traces are built from. An unexpected
    // exception skips it; the code that catches the exception reports it.
    // Subtracting two time points gives a duration: how long it took.
    events_.quote_finished(request, result, clock_.now() - started);
    return result;
}

// Calls the carrier and turns its answer into a QuoteResult. Exactly one
// carrier event is reported: carrier_answered if it replied, or
// carrier_failed if it threw CarrierUnavailable. Any other exception is
// not caught here, so it leaves this function, and quote(), with no event.
QuoteResult QuoteService::ask_carrier(const QuoteRequest& request) {
    const auto called = clock_.now();
    try {
        const std::optional<long long> rate =
            rates_.rate_cents(request.carrier, request.weight_grams);
        // "No rate" is an answer: the carrier worked, the service did not.
        events_.carrier_answered(request, clock_.now() - called);
        if (!rate) return QuoteFailure::no_rate;  // an empty optional: no price
        // *rate reads the price out of the optional, which is known to hold
        // one here. The Quote converts to a QuoteResult on the way out.
        return Quote{request.carrier, *rate + handling_fee_cents};
    } catch (const CarrierUnavailable& error) {
        // An expected failure: report it with the exception's message, and
        // return it as a value. error.what() is valid until this block ends,
        // which covers the call.
        events_.carrier_failed(request, clock_.now() - called, error.what());
        return QuoteFailure::carrier_unavailable;
    }
}
// [/snippet:service-impl]

}  // namespace shipping
