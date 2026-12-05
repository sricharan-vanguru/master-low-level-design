#include "sinks.hpp"

#include <stdexcept>
#include <utility>

namespace logging {

StreamSink::StreamSink(std::ostream& out, Formatter format)
    : out_(out), format_(std::move(format)) {}

// [snippet:stream-write]
// Writes one record as one whole line. Throws whatever the formatter
// throws (std::bad_alloc, for example); the caller, LogSystem::dispatch
// (or AsyncSink's worker, when this sink sits behind one), catches it and
// counts it. The stream's own error state is not checked,
// so a stream that has failed loses the line silently; FileSink checks.
void StreamSink::write(const Record& record) {
    // Build the complete line, newline included, before taking the lock:
    // formatting allocates and may be slow, and other threads should not
    // wait for it.
    const std::string line = format_(record) + '\n';  // formatted before the lock
    // lock_guard locks mutex_ here and unlocks it when `lock` is destroyed
    // at the closing brace, on every way out of the function (RAII).
    const std::lock_guard lock(mutex_);
    out_ << line;  // one string under the lock, so lines never interleave
}
// [/snippet:stream-write]

void StreamSink::flush() {
    const std::lock_guard lock(mutex_);
    out_.flush();
}

namespace {

// Writes one line and flushes it, so a failure shows now. On failure the
// file is closed, which drops whatever the stream still held, and the
// caller's next write starts again from a clean stream.
void write_line(std::ofstream& out, const std::string& line) {
    out << line << std::flush;
    if (!out) {
        out.close();
        throw std::runtime_error("log file write failed");
    }
}

}  // namespace

FileSink::FileSink(const std::string& path, Formatter format)
    : path_(path), out_(path, std::ios::app), format_(std::move(format)) {
    if (!out_.is_open()) throw std::runtime_error("cannot open log file " + path);
}

void FileSink::write(const Record& record) {
    const std::string line = format_(record) + '\n';
    const std::lock_guard lock(mutex_);
    if (!out_.is_open()) {  // the last write failed: try the file again
        out_.open(path_, std::ios::app);
        if (!out_.is_open()) throw std::runtime_error("cannot open log file " + path_);
    }
    write_line(out_, line);
}

void FileSink::flush() {
    // Nothing to do: every write has already flushed its own line.
}

void Captured::add(const Record& record) {
    const std::lock_guard lock(mutex_);
    records_.push_back(record);
}

std::vector<Record> Captured::records() const {
    const std::lock_guard lock(mutex_);
    return records_;
}

std::vector<std::string> Captured::messages() const {
    const std::lock_guard lock(mutex_);
    std::vector<std::string> out;
    out.reserve(records_.size());
    for (const Record& r : records_) out.push_back(r.message);
    return out;
}

std::size_t Captured::size() const {
    const std::lock_guard lock(mutex_);
    return records_.size();
}

}  // namespace logging
