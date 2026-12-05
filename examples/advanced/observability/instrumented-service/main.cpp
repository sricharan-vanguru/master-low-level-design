// Quotes five shipments and prints what the telemetry recorded: the log
// lines as they are written, then the metrics, the spans, and how many
// records were dropped. A manual clock makes every duration, and so the
// output, the same on every run.

#include "clocks.hpp"
#include "quote_service.hpp"
#include "telemetry.hpp"

#include <chrono>
#include <iostream>

namespace {

using namespace std::chrono_literals;
using shipping::CarrierUnavailable;
using shipping::ManualClock;

// [snippet:demo-carrier]
// Three pretend carriers. Each call moves the clock forward by as long
// as the call would take, so the telemetry sees realistic durations.
// It shares the demo's ManualClock by reference: the service reads the
// same clock before and after the call and sees exactly the step taken.
class DemoCarriers final : public shipping::CarrierRates {
public:
    explicit DemoCarriers(ManualClock& clock) noexcept : clock_(clock) {}

    // 40ms is a std::chrono literal from std::chrono_literals: a duration
    // of 40 milliseconds. Prices use integer division, so 1200 / 10 is 120
    // and any remainder is dropped.
    std::optional<long long> rate_cents(const std::string& carrier, int weight_grams) override {
        if (carrier == "swiftpost") {  // fast, and has a rate for every weight
            clock_.advance(40ms);
            return 450 + weight_grams / 10;
        }
        if (carrier == "parcelco") {  // slower, and has no rate above 10 kg
            clock_.advance(120ms);
            if (weight_grams > 10'000) return std::nullopt;
            return 380 + weight_grams / 8;
        }
        if (carrier == "slowboat") {  // always times out: the expected failure
            clock_.advance(2000ms);
            throw CarrierUnavailable("timed out after 2000 ms");
        }
        return std::nullopt;  // a carrier nobody has a contract with
    }

private:
    ManualClock& clock_;
};
// [/snippet:demo-carrier]

}  // namespace

int main() {
    // [snippet:composition]
    // The composition root: it creates the sinks, the adapter, and the
    // service, in that order, so each outlives whatever refers to it.
    // Local objects are destroyed in reverse order at the end of main, so
    // the service, which holds references to the others, goes first.
    ManualClock clock;
    DemoCarriers carriers(clock);
    shipping::EventLog log(std::cout);  // log lines go to standard output
    shipping::Metrics metrics;
    shipping::SpanRecorder spans(100);  // keeps at most 100 spans; the demo makes 9
    shipping::TelemetryEvents telemetry(log, metrics, spans);
    // The service sees `telemetry` only as a QuoteEvents&: it cannot tell
    // which adapter it was given.
    shipping::QuoteService service(carriers, clock, telemetry);
    // [/snippet:composition]

    std::cout << "-- log --\n";
    for (const shipping::QuoteRequest& request : {
             shipping::QuoteRequest{"r-1001", "swiftpost", 1200},
             shipping::QuoteRequest{"r-1002", "parcelco", 15'000},
             shipping::QuoteRequest{"r-1003", "slowboat", 800},
             shipping::QuoteRequest{"r-1004", "swiftpost", 0},
             // A request ID chosen by a hostile caller, trying to add a
             // line of its own to the log.
             shipping::QuoteRequest{"r-1005\nlevel=error event=fake", "swiftpost", 500},
         }) {
        static_cast<void>(service.quote(request));
    }

    std::cout << "-- metrics --\n" << metrics.render();

    std::cout << "-- spans --\n";
    for (const shipping::Span& span : spans.spans()) {
        std::cout << "trace=" << shipping::log_value(span.trace_id) << " span=" << span.name
                  << " parent=" << shipping::log_value(span.parent)
                  << " took_ms=" << span.took.count() << " ok=" << (span.ok ? "true" : "false")
                  << '\n';
    }

    std::cout << "-- dropped: " << telemetry.dropped() << " --\n";
}
