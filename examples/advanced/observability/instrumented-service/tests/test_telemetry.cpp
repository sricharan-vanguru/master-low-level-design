#include "clocks.hpp"
#include "quote_service.hpp"
#include "telemetry.hpp"

#include <lld_test.hpp>

#include <algorithm>
#include <chrono>
#include <ios>
#include <sstream>
#include <streambuf>
#include <string>
#include <thread>
#include <vector>

using namespace std::chrono_literals;
using shipping::EventLog;
using shipping::log_value;
using shipping::Metrics;
using shipping::Quote;
using shipping::QuoteService;
using shipping::SpanRecorder;
using shipping::TelemetryEvents;

namespace {

class FixedCarrier final : public shipping::CarrierRates {
public:
    std::optional<long long> rate_cents(const std::string&, int) override { return 500; }
};

// A stream buffer whose every write fails, like a full disk.
class BrokenBuf final : public std::streambuf {
protected:
    int_type overflow(int_type) override { return traits_type::eof(); }
    std::streamsize xsputn(const char*, std::streamsize) override { return 0; }
};

long long count_lines(const std::string& text) {
    return static_cast<long long>(std::count(text.begin(), text.end(), '\n'));
}

}  // namespace

// [snippet:log-tests]
// Proves each rule of log_value with one small value. Reading the
// expected strings: in C++ source, \" is one quote character and \\ is
// one backslash, so "\"\"" is the two characters "" (an empty value,
// quoted).
LLD_TEST(plain_values_are_written_as_they_are_and_others_are_quoted) {
    LLD_CHECK_EQ(log_value("r-1001"), "r-1001");  // only plain characters: unchanged
    LLD_CHECK_EQ(log_value(""), "\"\"");
    LLD_CHECK_EQ(log_value("timed out"), "\"timed out\"");  // a space needs quotes
    // The value say "hi" \o/ becomes "say \"hi\" \\o/": quotes and the
    // backslash each get a backslash in front.
    LLD_CHECK_EQ(log_value("say \"hi\" \\o/"), "\"say \\\"hi\\\" \\\\o/\"");
    // A real newline, carriage return, and tab become visible pairs.
    LLD_CHECK_EQ(log_value("a\nb\rc\td"), "\"a\\nb\\rc\\td\"");
    // The bell character, byte 7. The length 5 is given so the string is
    // built from exactly those five characters.
    LLD_CHECK_EQ(log_value(std::string("bell\x07", 5)), "\"bell\\x07\"");
}

// Sets up: a log that writes into a string (std::ostringstream) instead
// of the screen, and a request ID that contains a newline and a fake
// second record. Proves: the output is exactly one line, with the hostile
// text kept inside one quoted value.
LLD_TEST(a_hostile_value_cannot_start_a_line_of_its_own) {
    std::ostringstream out;
    EventLog log(out);
    log.write("info", "quote_finished", {{"request_id", "r-1\nlevel=error event=fake"}});
    LLD_CHECK_EQ(out.str(),
                 "level=info event=quote_finished request_id=\"r-1\\nlevel=error event=fake\"\n");
    LLD_CHECK_EQ(count_lines(out.str()), 1);  // count_lines counts the '\n' characters
}
// [/snippet:log-tests]

LLD_TEST(a_failed_stream_makes_the_log_throw) {
    std::ostringstream out;
    out.setstate(std::ios_base::badbit);
    EventLog log(out);
    LLD_CHECK_THROWS(log.write("info", "x", {}), std::runtime_error);
}

LLD_TEST(metrics_render_counters_in_name_order_then_cumulative_buckets) {
    Metrics metrics;
    metrics.add("quotes_total{outcome=\"ok\"}");
    metrics.add("carrier_errors_total");
    metrics.add("quotes_total{outcome=\"ok\"}");
    metrics.observe_carrier_latency(50ms);    // on a bound: counted in le="50"
    metrics.observe_carrier_latency(120ms);
    metrics.observe_carrier_latency(2000ms);  // above every bound: only +Inf
    LLD_CHECK_EQ(metrics.render(),
                 "carrier_errors_total 1\n"
                 "quotes_total{outcome=\"ok\"} 2\n"
                 "carrier_latency_ms_bucket{le=\"50\"} 1\n"
                 "carrier_latency_ms_bucket{le=\"250\"} 2\n"
                 "carrier_latency_ms_bucket{le=\"1000\"} 2\n"
                 "carrier_latency_ms_bucket{le=\"+Inf\"} 3\n"
                 "carrier_latency_ms_count 3\n"
                 "carrier_latency_ms_sum 2170\n");
    LLD_CHECK_EQ(metrics.counter("never_added"), 0);
}

LLD_TEST(a_duration_just_over_a_bound_is_not_counted_under_it) {
    Metrics metrics;
    metrics.observe_carrier_latency(50ms + 900us);
    const std::string text = metrics.render();
    LLD_CHECK(text.find("carrier_latency_ms_bucket{le=\"50\"} 0\n") != std::string::npos);
    LLD_CHECK(text.find("carrier_latency_ms_bucket{le=\"250\"} 1\n") != std::string::npos);
}

// [snippet:failure-tests]
// Sets up: the real adapter and sinks, but the log writes to BrokenBuf,
// defined earlier in this file, a stream buffer that fails every write.
// The carrier is FixedCarrier, which always answers 500 cents.
// Proves: the quote still succeeds, and of the five recording steps the
// adapter runs for it (latency, carrier span, summary log line, outcome
// counter, quote span) only the log line is lost, and it is counted.
LLD_TEST(a_broken_log_costs_one_record_and_never_the_quote) {
    BrokenBuf broken;
    std::ostream out(&broken);  // a stream that sends its characters to `broken`
    out.exceptions(std::ios_base::badbit);  // the stream throws when a write fails
    EventLog log(out);
    Metrics metrics;
    SpanRecorder spans(10);
    TelemetryEvents telemetry(log, metrics, spans);
    shipping::ManualClock clock;
    FixedCarrier carrier;
    QuoteService service(carrier, clock, telemetry);

    LLD_CHECK(std::holds_alternative<Quote>(service.quote({"r-1", "swiftpost", 1000})));
    LLD_CHECK_EQ(telemetry.dropped(), 1);  // the summary line
    LLD_CHECK_EQ(metrics.counter("quotes_total{outcome=\"ok\"}"), 1);
    LLD_CHECK_EQ(spans.spans().size(), std::size_t{2});  // carrier.rates and quote
}

// Sets up: a span recorder with room for one span. Proves: the first
// span, carrier.rates, is kept; the second, quote, is refused (record
// returns false) and counted as dropped; the log is not affected.
LLD_TEST(a_full_span_recorder_drops_spans_and_counts_them) {
    std::ostringstream out;
    EventLog log(out);
    Metrics metrics;
    SpanRecorder spans(1);
    TelemetryEvents telemetry(log, metrics, spans);
    shipping::ManualClock clock;
    FixedCarrier carrier;
    QuoteService service(carrier, clock, telemetry);

    static_cast<void>(service.quote({"r-1", "swiftpost", 1000}));
    LLD_CHECK_EQ(telemetry.dropped(), 1);  // the "quote" span; "carrier.rates" was kept
    const std::vector<shipping::Span> kept = spans.spans();
    LLD_CHECK_EQ(kept.size(), std::size_t{1});
    LLD_CHECK_EQ(kept.at(0).name, "carrier.rates");
    // One line: carrier_answered writes none, quote_finished writes one.
    LLD_CHECK_EQ(count_lines(out.str()), 1);
}
// [/snippet:failure-tests]

// [snippet:concurrency-test]
// Sets up: one service, one adapter, and one set of sinks shared by four
// threads, each making 250 quotes with the real clock. Proves: every
// count is exact, 1000 quotes, 1000 latencies, 2000 spans, 1000 lines,
// and nothing dropped. A lost update or a lost line would show up as a
// wrong count. Two lines mixed together would not: they still hold two
// newlines. The lock in EventLog::write is what prevents that.
LLD_TEST(four_threads_quoting_at_once_lose_nothing) {
    constexpr int threads = 4;
    constexpr int quotes_each = 250;
    std::ostringstream out;
    EventLog log(out);
    Metrics metrics;
    SpanRecorder spans(2 * threads * quotes_each);  // two spans per quote: room for all
    TelemetryEvents telemetry(log, metrics, spans);
    shipping::SteadyClock clock;
    FixedCarrier carrier;  // keeps no state, so it may be shared
    QuoteService service(carrier, clock, telemetry);
    {
        // std::jthread starts a thread at once and, unlike std::thread,
        // joins it (waits for it to finish) when it is destroyed.
        std::vector<std::jthread> workers;
        for (int t = 0; t < threads; ++t) {
            // emplace_back builds the jthread in the vector, running this
            // lambda on a new thread. The lambda captures the service by
            // reference, since all threads share it, and the thread number
            // `t` by value, since `t` changes as the loop goes on.
            // quotes_each needs no capture: it is a constexpr constant.
            workers.emplace_back([&service, t] {
                for (int i = 0; i < quotes_each; ++i) {
                    // A unique ID per quote, such as r-2-17.
                    const std::string id = "r-" + std::to_string(t) + '-' + std::to_string(i);
                    static_cast<void>(service.quote({id, "swiftpost", 1000}));
                }
            });
        }
    }  // every worker is joined here: `workers` is destroyed, so the checks below see all work
    LLD_CHECK_EQ(metrics.counter("quotes_total{outcome=\"ok\"}"), threads * quotes_each);
    LLD_CHECK_EQ(metrics.latency_count(), threads * quotes_each);
    LLD_CHECK_EQ(spans.spans().size(), std::size_t{2 * threads * quotes_each});
    LLD_CHECK_EQ(count_lines(out.str()), threads * quotes_each);
    LLD_CHECK_EQ(telemetry.dropped(), 0);
}
// [/snippet:concurrency-test]
