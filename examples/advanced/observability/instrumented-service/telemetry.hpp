#pragma once

// Adapters for the observability port. Each one knows one way of
// recording what happened; none of them is known to the core.

#include "quote.hpp"

#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <initializer_list>
#include <map>
#include <mutex>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

namespace shipping {

// [snippet:log]
// A value as it may appear in a log line. Plain values, such as r-1001,
// are written as they are. Anything else is quoted, with quotes,
// backslashes, and control characters escaped, so that a value can
// never end the line or pretend to be another field. Returns a new string;
// `raw` is only read.
[[nodiscard]] std::string log_value(std::string_view raw);

// One key=value pair of a log line. The key is a string_view because keys
// are string literals in the code, which live for the whole program; the
// value is a std::string because it is often built for the call, such as
// a number turned into text.
struct LogField {
    std::string_view key;  // fixed by the code, never by input
    std::string value;
};

// A structured log: one line per record, made of key=value fields, so
// that a program can filter it and a person can still read it.
class EventLog {
public:
    // The stream must outlive the log.
    explicit EventLog(std::ostream& out) noexcept : out_(out) {}

    // Writes one whole line. Throws if the stream fails; several threads
    // may write at once, and their lines never interleave.
    // std::initializer_list lets a caller pass the fields as a brace list:
    // write("info", "x", {{"request_id", id}, {"took_ms", "40"}}).
    void write(std::string_view level, std::string_view event,
               std::initializer_list<LogField> fields);

private:
    std::mutex mutex_;    // lets one thread at a time use out_
    std::ostream& out_;   // not owned: std::cout, a file, or a test's string stream
};
// [/snippet:log]

// [snippet:metrics]
// Numbers that are cheap to keep for every request and are read as
// totals: counters, and one latency histogram. Thread-safe.
class Metrics {
public:
    // A counter's name includes its labels, as in quotes_total{outcome="ok"}.
    // A name seen for the first time starts at 0. `by = 1` is a default
    // argument: add(name) adds one.
    void add(const std::string& counter, long long by = 1);
    // Compared with the bounds at full precision: a 50.9 ms call is not
    // counted as at most 50 ms.
    void observe_carrier_latency(std::chrono::steady_clock::duration took);

    // The counter's current value, or 0 for a name never added to.
    [[nodiscard]] long long counter(const std::string& name) const;
    // How many latencies have been observed in total.
    [[nodiscard]] long long latency_count() const;
    // Every counter in name order, then the histogram, one per line.
    [[nodiscard]] std::string render() const;

    // Upper bounds of the histogram's buckets, in milliseconds. A fixed
    // set of buckets keeps the memory fixed, however many requests come.
    static constexpr std::array<long long, 3> latency_bounds_ms{50, 250, 1000};

private:
    // mutable: the const readers above must still lock it, and locking
    // changes the mutex.
    mutable std::mutex mutex_;
    // A std::map keeps its keys sorted, which is why render() lists the
    // counters in name order.
    std::map<std::string, long long> counters_;
    // How many observations were at most each bound; the last is +Inf.
    // Four slots: three bounds plus one that counts everything. The {}
    // starts every slot at 0.
    std::array<long long, latency_bounds_ms.size() + 1> at_most_{};
    // The total of every observed latency, at the clock's full precision.
    std::chrono::steady_clock::duration latency_sum_{};
};
// [/snippet:metrics]

// [snippet:spans]
// One timed step of one request. Every span of a request has the same
// trace_id, and names its parent, so the steps can be put back together.
struct Span {
    std::string trace_id;  // the request ID, shared by all spans of one request
    std::string name;      // the step: "quote" or "carrier.rates" here
    std::string parent;  // empty for the request's outermost span
    std::chrono::milliseconds took{};  // whole milliseconds, for reading
    bool ok = true;                    // false if the step failed to do its job
};

// Keeps finished spans, up to a fixed number, for a test or the demo to
// read. A real recorder would send them to a tracing system instead.
class SpanRecorder {
public:
    explicit SpanRecorder(std::size_t capacity) : capacity_(capacity) {}

    // False, and the span is not kept, if the recorder is full. The span is
    // taken by value and moved into the store, so the caller's copy is not
    // needed afterwards. It never holds more than `capacity` spans, so its
    // memory has a fixed upper limit.
    [[nodiscard]] bool record(Span span);
    // A copy of every span kept so far, taken under the lock, so the caller
    // can read it while other threads go on recording.
    [[nodiscard]] std::vector<Span> spans() const;

private:
    mutable std::mutex mutex_;
    std::size_t capacity_;
    std::vector<Span> spans_;
};
// [/snippet:spans]

// [snippet:adapter]
// Turns each event from the core into log lines, metrics, and spans.
// The port is noexcept, so nothing may escape: each sink is called on
// its own, a sink that fails is counted in dropped(), and the others
// still record. The sinks must outlive this object.
class TelemetryEvents final : public QuoteEvents {
public:
    // Keeps references to the three sinks; owns none of them.
    TelemetryEvents(EventLog& log, Metrics& metrics, SpanRecorder& spans) noexcept
        : log_(log), metrics_(metrics), spans_(spans) {}

    void carrier_answered(const QuoteRequest& request, Duration took) noexcept override;
    void carrier_failed(const QuoteRequest& request, Duration took,
                        std::string_view reason) noexcept override;
    void quote_finished(const QuoteRequest& request, const QuoteResult& result,
                        Duration took) noexcept override;

    // How many records were lost because a sink failed or was full.
    [[nodiscard]] long long dropped() const noexcept { return dropped_.load(); }

private:
    // Runs one recording step, `record`, which is any callable (here always
    // a lambda) that returns true if it recorded and false if it did not.
    // A false result or any exception adds one to dropped_; nothing escapes.
    // Record&& in a template accepts any lambda without copying it.
    template <class Record>
    void guarded(Record&& record) noexcept;

    EventLog& log_;
    Metrics& metrics_;
    SpanRecorder& spans_;
    // Atomic, because threads quoting at once may each drop a record; a
    // plain long long would be a data race.
    std::atomic<long long> dropped_{0};
};
// [/snippet:adapter]

}  // namespace shipping
