#include "telemetry.hpp"

#include <cstdio>
#include <stdexcept>
#include <utility>

namespace shipping {

namespace {

bool plain(char c) noexcept {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
           c == '-' || c == '_' || c == '.' || c == ':' || c == '/';
}

long long whole_ms(QuoteEvents::Duration took) noexcept {
    return std::chrono::duration_cast<std::chrono::milliseconds>(took).count();
}

}  // namespace

// [snippet:log-impl]
// Two passes over the value. The first decides whether it needs quotes at
// all; the second, only for values that do, copies it character by
// character, replacing each dangerous one with an escape sequence.
// plain(), a helper earlier in this file, is true only for letters,
// digits, and - _ . : /
std::string log_value(std::string_view raw) {
    // An empty value is quoted, as "", so the reader still sees a value.
    // Then one character that is not plain is enough to need quotes; the
    // `||` keeps the flag true once it is set.
    bool needs_quotes = raw.empty();
    for (const char c : raw) needs_quotes = needs_quotes || !plain(c);
    if (!needs_quotes) return std::string(raw);  // the common case: copied as it is

    std::string out = "\"";  // the opening quote
    for (const char c : raw) {
        // char may be signed, so a byte above 0x7f could look negative.
        // Converting to unsigned char gives its value from 0 to 255.
        const auto byte = static_cast<unsigned char>(c);
        // In C++ source, '\\' is one backslash character and "\\n" is a
        // backslash followed by n: the two characters a reader sees.
        if (c == '"' || c == '\\') {
            out += '\\';  // a backslash first, then the character itself
            out += c;
        } else if (c == '\n') {
            out += "\\n";  // a real line break becomes the visible pair \n
        } else if (c == '\r') {
            out += "\\r";
        } else if (c == '\t') {
            out += "\\t";
        } else if (byte < 0x20 || byte == 0x7f) {
            // Any other control character (below 0x20, or DEL) is written
            // as four visible characters, such as \x07 for the bell.
            // %02x prints the byte as two hex digits; the array has room
            // for the four characters plus the '\0' that ends the string.
            char hex[5];
            std::snprintf(hex, sizeof hex, "\\x%02x", static_cast<unsigned>(byte));
            out += hex;
        } else {
            out += c;  // printable ASCII, or part of a UTF-8 character
        }
    }
    out += '"';  // the closing quote
    return out;
}

// Builds one line, "level=... event=..." and then " key=value" for each
// field, with every value passed through log_value; keys are trusted
// because the code chose them. Then writes it under the lock.
void EventLog::write(std::string_view level, std::string_view event,
                     std::initializer_list<LogField> fields) {
    // Build the whole line first, so the lock covers one write.
    std::string line = "level=";
    line += level;
    line += " event=";
    line += event;
    for (const LogField& field : fields) {
        line += ' ';
        line += field.key;
        line += '=';
        line += log_value(field.value);
    }
    line += '\n';  // the only newline in the line: every value's newlines were escaped

    // scoped_lock locks the mutex now and unlocks it when `lock` goes out
    // of scope at the closing brace, even if a throw leaves early.
    const std::scoped_lock lock(mutex_);
    // ostream::write takes the length as std::streamsize, a signed type,
    // hence the cast from size(), which is unsigned.
    out_.write(line.data(), static_cast<std::streamsize>(line.size()));
    out_.flush();  // push the line out now, so a crash loses at most this one
    // `!out_` is true if the stream has failed. A stream set to throw has
    // already thrown inside write or flush; this covers the default kind,
    // which only sets a flag.
    if (!out_) throw std::runtime_error("event log: the stream failed");
}
// [/snippet:log-impl]

// [snippet:metrics-impl]
// Every member function takes the same lock first, so a reader never sees
// a half-finished update, and two threads never update at once.
void Metrics::add(const std::string& counter, long long by) {
    const std::scoped_lock lock(mutex_);
    // map's [] finds the counter, or inserts it with the value 0 if this is
    // the first time the name is seen, and returns a reference to it.
    counters_[counter] += by;
}

// Adds one observation to every bucket whose bound it fits under, so the
// buckets are cumulative, and always to the last, +Inf, bucket.
void Metrics::observe_carrier_latency(std::chrono::steady_clock::duration took) {
    const std::scoped_lock lock(mutex_);
    for (std::size_t i = 0; i < latency_bounds_ms.size(); ++i) {
        // The bound is turned into a chrono duration and compared with
        // `took` as it is: chrono converts both to the finer unit, so
        // nothing is rounded. 50.9 ms is not <= 50 ms.
        if (took <= std::chrono::milliseconds(latency_bounds_ms[i])) ++at_most_[i];
    }
    ++at_most_.back();  // back() is the last slot: +Inf counts every observation
    latency_sum_ += took;
}

long long Metrics::counter(const std::string& name) const {
    const std::scoped_lock lock(mutex_);
    // find, not [], because [] would insert the name, and a reader must not
    // create counters. end() means "not found"; found->second is the value.
    const auto found = counters_.find(name);
    return found == counters_.end() ? 0 : found->second;
}

long long Metrics::latency_count() const {
    const std::scoped_lock lock(mutex_);
    return at_most_.back();
}

// Writes everything as text, one "name value" line each, in the shape
// that monitoring systems such as Prometheus read: the counters, then one
// line per bucket, then the count and the sum.
std::string Metrics::render() const {
    const std::scoped_lock lock(mutex_);
    std::string out;
    // Each map entry is a key and value pair; [name, value] unpacks it into
    // two names (a structured binding).
    for (const auto& [name, value] : counters_) {
        out += name + ' ' + std::to_string(value) + '\n';
    }
    for (std::size_t i = 0; i < latency_bounds_ms.size(); ++i) {
        out += "carrier_latency_ms_bucket{le=\"" + std::to_string(latency_bounds_ms[i]) +
               "\"} " + std::to_string(at_most_[i]) + '\n';
    }
    out += "carrier_latency_ms_bucket{le=\"+Inf\"} " + std::to_string(at_most_.back()) + '\n';
    out += "carrier_latency_ms_count " + std::to_string(at_most_.back()) + '\n';
    // Only now is the sum converted to milliseconds; duration_cast drops
    // any fraction of a millisecond.
    const auto sum_ms = std::chrono::duration_cast<std::chrono::milliseconds>(latency_sum_);
    out += "carrier_latency_ms_sum " + std::to_string(sum_ms.count()) + '\n';
    return out;
}
// [/snippet:metrics-impl]

bool SpanRecorder::record(Span span) {
    const std::scoped_lock lock(mutex_);
    if (spans_.size() >= capacity_) return false;
    spans_.push_back(std::move(span));
    return true;
}

std::vector<Span> SpanRecorder::spans() const {
    const std::scoped_lock lock(mutex_);
    return spans_;
}

// [snippet:adapter-impl]
template <class Record>
void TelemetryEvents::guarded(Record&& record) noexcept {
    // Telemetry is never worth a failed quote: a full disk, a closed
    // stream, or a failed allocation costs one record, which is counted.
    try {
        // record() runs the lambda. It returns false when a sink refused,
        // as a full SpanRecorder does, without throwing.
        if (!record()) ++dropped_;
    } catch (...) {  // `...` catches an exception of any type
        ++dropped_;
    }
}

// Each event below is turned into a few separate recording steps, and each
// step is a lambda handed to guarded(). [&] lets a lambda use the function's
// parameters and members by reference; it runs at once, inside guarded(),
// so those references are still valid. A step whose sink has no way to
// refuse ends with `return true`: if it did not throw, it recorded.
void TelemetryEvents::carrier_answered(const QuoteRequest& request, Duration took) noexcept {
    // whole_ms, a helper earlier in this file, truncates to whole ms.
    const std::chrono::milliseconds ms(whole_ms(took));
    guarded([&] {
        metrics_.observe_carrier_latency(took);
        return true;
    });
    // The braces build a Span field by field: trace_id, name, parent,
    // took, ok. Copying the request ID into it can allocate, which is why
    // this is inside a guard too.
    guarded([&] { return spans_.record({request.request_id, "carrier.rates", "quote", ms, true}); });
}

void TelemetryEvents::carrier_failed(const QuoteRequest& request, Duration took,
                                     std::string_view reason) noexcept {
    const std::chrono::milliseconds ms(whole_ms(took));
    guarded([&] {
        // A failure is worth a log line: a warning with the reason.
        log_.write("warn", "carrier_failed",
                   {{"request_id", request.request_id},
                    {"carrier", request.carrier},
                    {"reason", std::string(reason)},
                    {"took_ms", std::to_string(ms.count())}});
        return true;
    });
    guarded([&] {
        // No carrier label: the name comes from the request, so as a
        // label it would let callers create any number of counters.
        metrics_.add("carrier_errors_total");
        return true;
    });
    guarded([&] {
        // Failures are timed too; leaving them out would hide timeouts.
        metrics_.observe_carrier_latency(took);
        return true;
    });
    guarded([&] { return spans_.record({request.request_id, "carrier.rates", "quote", ms, false}); });
}

void TelemetryEvents::quote_finished(const QuoteRequest& request, const QuoteResult& result,
                                     Duration took) noexcept {
    const std::chrono::milliseconds ms(whole_ms(took));
    const std::string_view outcome = outcome_name(result);  // refers to a string literal
    // A pointer to the Quote inside the result, or nullptr if it failed.
    const Quote* quote = std::get_if<Quote>(&result);
    guarded([&] {
        // The two calls differ only in the price field, which only a
        // successful quote has.
        if (quote != nullptr) {
            log_.write("info", "quote_finished",
                       {{"request_id", request.request_id},
                        {"carrier", request.carrier},
                        {"outcome", std::string(outcome)},
                        {"price_cents", std::to_string(quote->price_cents)},
                        {"took_ms", std::to_string(ms.count())}});
        } else {
            log_.write("info", "quote_finished",
                       {{"request_id", request.request_id},
                        {"carrier", request.carrier},
                        {"outcome", std::string(outcome)},
                        {"took_ms", std::to_string(ms.count())}});
        }
        return true;
    });
    guarded([&] {
        // outcome_name has a closed set of values, so it is a safe label.
        metrics_.add("quotes_total{outcome=\"" + std::string(outcome) + "\"}");
        return true;
    });
    // A span reports whether the service worked. "No rate" and an invalid
    // weight are answers, not failures; only an unreachable carrier is.
    const bool worked = outcome != "carrier_unavailable";
    guarded([&] { return spans_.record({request.request_id, "quote", "", ms, worked}); });
}
// [/snippet:adapter-impl]

}  // namespace shipping
