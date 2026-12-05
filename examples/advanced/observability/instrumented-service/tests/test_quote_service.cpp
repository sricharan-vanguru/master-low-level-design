#include "clocks.hpp"
#include "quote_service.hpp"

#include <lld_test.hpp>

#include <chrono>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std::chrono_literals;
using shipping::CarrierUnavailable;
using shipping::ManualClock;
using shipping::Quote;
using shipping::QuoteFailure;
using shipping::QuoteRequest;
using shipping::QuoteResult;
using shipping::QuoteService;

namespace {

// [snippet:recording-events]
// A fake for the observability port that remembers each event as one
// short line, so a test can check exactly what the core reported.
// The lines read like "answered r-1 30ms" or "finished r-1 ok 30ms": the
// event, the request ID, then the details, in the order they happened.
// This is a fake, not a mock library: a small hand-written class that
// implements the port the same way a real adapter would.
class RecordingEvents final : public shipping::QuoteEvents {
public:
    void carrier_answered(const QuoteRequest& request, Duration took) noexcept override {
        add("answered " + request.request_id + ' ' + ms(took));
    }
    void carrier_failed(const QuoteRequest& request, Duration took,
                        std::string_view reason) noexcept override {
        add("failed " + request.request_id + ' ' + ms(took) + ' ' + std::string(reason));
    }
    void quote_finished(const QuoteRequest& request, const QuoteResult& result,
                        Duration took) noexcept override {
        add("finished " + request.request_id + ' ' + std::string(shipping::outcome_name(result)) +
            ' ' + ms(took));
    }

    std::vector<std::string> lines;  // public, so a test can compare it directly

private:
    // Turns a duration into text such as "30ms", in whole milliseconds.
    static std::string ms(Duration took) {
        return std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(took).count()) +
               "ms";
    }
    // A test fake may terminate on a failed allocation; the real adapter
    // must not. (If push_back threw inside this noexcept function, the
    // program would stop at once, which is acceptable in a test.)
    // The line is taken by value and moved into the vector, not copied.
    void add(std::string line) noexcept { lines.push_back(std::move(line)); }
};
// [/snippet:recording-events]

// A carrier whose answer and delay each test chooses.
class ScriptedCarrier final : public shipping::CarrierRates {
public:
    explicit ScriptedCarrier(ManualClock& clock) noexcept : clock_(clock) {}

    std::optional<long long> rate_cents(const std::string&, int) override {
        ++calls;
        clock_.advance(delay);
        if (fails) throw CarrierUnavailable("connection refused");
        if (breaks) throw std::logic_error("bug in the carrier adapter");
        return rate;
    }

    std::optional<long long> rate = 500;
    std::chrono::milliseconds delay = 30ms;
    bool fails = false;
    bool breaks = false;
    int calls = 0;

private:
    ManualClock& clock_;
};

struct Fixture {
    ManualClock clock;
    ScriptedCarrier carrier{clock};
    RecordingEvents events;
    QuoteService service{carrier, clock, events};
};

}  // namespace

// [snippet:service-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) does the same
// for an equality and prints both values when they differ; and
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type of exception. They come from the site's small test header,
// lld_test.hpp.
//
// Each test starts with a Fixture, defined earlier in this file: a
// ManualClock at 0, a ScriptedCarrier that by default answers 500 cents
// after advancing the clock 30 ms, a RecordingEvents, and a QuoteService
// wired to all three. A test changes the carrier's settings first if it
// needs another answer.

// Sets up: the default carrier (500 cents, 30 ms). Proves: the price is
// 500 + the 99 cent fee = 599, and the core reported two events, the
// carrier's answer and then the summary, each with the exact 30 ms.
LLD_TEST(a_quote_adds_the_fee_and_reports_the_carrier_call_and_the_result) {
    Fixture f;
    // The braces build a QuoteRequest: request_id, carrier, weight_grams.
    const QuoteResult result = f.service.quote({"r-1", "swiftpost", 1000});
    LLD_CHECK(std::holds_alternative<Quote>(result));
    LLD_CHECK_EQ(std::get<Quote>(result).price_cents, 599);
    // Comparing two vectors checks every line and their order. The extra
    // parentheses keep the braces' commas from confusing the macro.
    LLD_CHECK(f.events.lines == (std::vector<std::string>{"answered r-1 30ms", "finished r-1 ok 30ms"}));
}

// Sets up: a carrier that throws CarrierUnavailable after 2000 ms.
// Proves: the result is carrier_unavailable, the failure is reported with
// its reason and duration, and the summary still follows.
LLD_TEST(a_failed_carrier_is_reported_with_its_reason_then_the_result) {
    Fixture f;
    f.carrier.fails = true;
    f.carrier.delay = 2000ms;
    const QuoteResult result = f.service.quote({"r-2", "slowboat", 1000});
    LLD_CHECK(std::get<QuoteFailure>(result) == QuoteFailure::carrier_unavailable);
    LLD_CHECK(f.events.lines ==
              (std::vector<std::string>{"failed r-2 2000ms connection refused",
                                        "finished r-2 carrier_unavailable 2000ms"}));
}

// Sets up: a carrier that answers with no rate. Proves: that is reported
// as "answered", not "failed", and the result is no_rate.
LLD_TEST(no_rate_counts_as_an_answer_from_the_carrier) {
    Fixture f;
    f.carrier.rate = std::nullopt;
    const QuoteResult result = f.service.quote({"r-3", "parcelco", 1000});
    LLD_CHECK(std::get<QuoteFailure>(result) == QuoteFailure::no_rate);
    LLD_CHECK(f.events.lines ==
              (std::vector<std::string>{"answered r-3 30ms", "finished r-3 no_rate 30ms"}));
}

// Sets up: weights just outside the valid range, 0 and 30001, then the
// largest valid one, 30000. Proves: the invalid ones never call the
// carrier (calls stays 0, and no time passes) but still get a summary
// event, and the limit itself is accepted.
LLD_TEST(an_invalid_weight_never_reaches_the_carrier_but_is_still_reported) {
    Fixture f;
    // static_cast<void>(...) says the result is ignored on purpose: these
    // two calls are made only for the events they report.
    static_cast<void>(f.service.quote({"r-4", "swiftpost", 0}));
    static_cast<void>(f.service.quote({"r-5", "swiftpost", QuoteService::max_weight_grams + 1}));
    LLD_CHECK_EQ(f.carrier.calls, 0);
    LLD_CHECK(f.events.lines == (std::vector<std::string>{"finished r-4 invalid_weight 0ms",
                                                          "finished r-5 invalid_weight 0ms"}));
    const QuoteResult heaviest = f.service.quote({"r-6", "swiftpost", QuoteService::max_weight_grams});
    LLD_CHECK(std::holds_alternative<Quote>(heaviest));
}

// Sets up: a carrier that throws std::logic_error, standing for a bug.
// Proves: the exception reaches the caller unchanged, and no event at all
// was reported, not even carrier_failed.
LLD_TEST(an_unexpected_exception_reaches_the_caller_without_a_finished_event) {
    Fixture f;
    f.carrier.breaks = true;
    LLD_CHECK_THROWS(f.service.quote({"r-7", "swiftpost", 1000}), std::logic_error);
    LLD_CHECK(f.events.lines.empty());
}
// [/snippet:service-tests]

LLD_TEST(the_service_runs_with_no_telemetry_at_all) {
    ManualClock clock;
    ScriptedCarrier carrier(clock);
    shipping::NoQuoteEvents none;
    QuoteService service(carrier, clock, none);
    LLD_CHECK(std::holds_alternative<Quote>(service.quote({"r-8", "swiftpost", 1000})));
}
