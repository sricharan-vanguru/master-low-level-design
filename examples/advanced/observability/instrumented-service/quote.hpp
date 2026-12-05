#pragma once

// The core's types and the ports it owns. Nothing here names a log
// format, a metric, or a trace: the core says what happened, and
// adapters decide how to record it.

#include <chrono>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>

namespace shipping {

// [snippet:domain]
// What a caller asks for: a price to send a parcel of this weight with
// this carrier. Plain data, with no rules of its own; QuoteService checks
// the weight.
struct QuoteRequest {
    std::string request_id;  // chosen by the caller; ties together everything one request causes
    std::string carrier;
    int weight_grams = 0;
};

// A successful answer: the price, in whole cents so that no rounding
// error can creep in, with the carrier it is for.
struct Quote {
    std::string carrier;
    long long price_cents = 0;
};

// The three ways a quote can fail to produce a price. invalid_weight: the
// request was refused before any carrier was asked. no_rate: the carrier
// answered, but has no price for this weight. carrier_unavailable: the
// carrier could not be reached.
enum class QuoteFailure { invalid_weight, no_rate, carrier_unavailable };

// Every quote ends as exactly one of these: a Quote, or a QuoteFailure
// saying why there is none. A std::variant holds one of its listed types
// at a time, so a caller has to check which one it got before reading a
// price (std::get on the wrong type throws std::bad_variant_access).
using QuoteResult = std::variant<Quote, QuoteFailure>;

// A short, fixed name for each outcome. The set is closed, so it is safe
// to use as a metric label. Every name returned is a string literal, which
// lives for the whole program, so the returned string_view never dangles.
// constexpr lets the compiler run it at compile time too; noexcept says it
// never throws.
constexpr std::string_view outcome_name(const QuoteResult& result) noexcept {
    // holds_alternative asks "does the variant hold a Quote right now?".
    if (std::holds_alternative<Quote>(result)) return "ok";
    // get_if returns a pointer to the QuoteFailure inside the variant, or
    // nullptr if it holds something else. Unlike std::get, it never throws.
    const QuoteFailure* failure = std::get_if<QuoteFailure>(&result);
    if (failure == nullptr) return "unknown";  // only if the variant lost its value
    switch (*failure) {  // one case per enumerator; with warnings on, a missing one is reported
        case QuoteFailure::invalid_weight: return "invalid_weight";
        case QuoteFailure::no_rate: return "no_rate";
        case QuoteFailure::carrier_unavailable: return "carrier_unavailable";
    }
    return "unknown";  // reached only by a value outside the three enumerators
}
// [/snippet:domain]

// [snippet:ports]
// The one exception a carrier is expected to throw: it could not be
// reached (a timeout, a refused connection). Deriving from
// std::runtime_error gives it a message, read with what(). The `using`
// line borrows runtime_error's constructors, so it can be built straight
// from a message string.
class CarrierUnavailable : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Driven port: a carrier's price list, usually reached over a network.
// The core only knows this interface; a real network client, or a fake in
// a test, implements it. "= 0" makes each function pure virtual: there is
// no body here, and every implementation must supply one. The virtual
// destructor lets an implementation be destroyed safely through a base
// pointer.
class CarrierRates {
public:
    virtual ~CarrierRates() = default;
    // The price, or nullopt if the carrier has no rate for this weight.
    // Throws CarrierUnavailable if the carrier cannot be reached.
    virtual std::optional<long long> rate_cents(const std::string& carrier, int weight_grams) = 0;
};

// Driven port: time, so that durations can be tested. The core asks this
// object for the time instead of calling std::chrono::steady_clock::now()
// itself, so a test can hand it a clock that moves only when told.
class Clock {
public:
    virtual ~Clock() = default;
    [[nodiscard]] virtual std::chrono::steady_clock::time_point now() const = 0;
};

// The observability port: what happened, in the core's own words.
// noexcept is part of the contract: recording an event must never turn
// into a failed quote, so an adapter has to handle its own failures.
// The core calls these three functions; it never learns what, if
// anything, is recorded. Each receives the request, so every record can
// carry its request ID, and a duration, measured by the core's Clock.
class QuoteEvents {
public:
    // A short name for the clock's duration type, which counts clock ticks
    // (usually nanoseconds).
    using Duration = std::chrono::steady_clock::duration;

    virtual ~QuoteEvents() = default;
    // The carrier replied, with a price or with "no rate".
    virtual void carrier_answered(const QuoteRequest& request, Duration took) noexcept = 0;
    // The carrier could not be reached; `reason` is the exception's message,
    // valid only during the call, so an adapter that keeps it must copy it.
    virtual void carrier_failed(const QuoteRequest& request, Duration took,
                                std::string_view reason) noexcept = 0;
    // The request has its final answer; called once per answered request.
    virtual void quote_finished(const QuoteRequest& request, const QuoteResult& result,
                                Duration took) noexcept = 0;
};

// For programs and tests that record nothing. Each body is empty: the
// events are accepted and ignored. Parameters have no names because they
// are never used. `final` means no class may derive from this one.
class NoQuoteEvents final : public QuoteEvents {
public:
    void carrier_answered(const QuoteRequest&, Duration) noexcept override {}
    void carrier_failed(const QuoteRequest&, Duration, std::string_view) noexcept override {}
    void quote_finished(const QuoteRequest&, const QuoteResult&, Duration) noexcept override {}
};
// [/snippet:ports]

}  // namespace shipping
