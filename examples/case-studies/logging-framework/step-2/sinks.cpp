#include "sinks.hpp"

#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>


namespace logging {

StreamSink::StreamSink(std::ostream& out, Formatter format)
    : out_(out), format_(std::move(format)) {}

// [snippet:stream-write]
void StreamSink::write(const Record& record) {
    const std::string line = format_(record) + '\n';  // formatted before the lock
    const std::lock_guard lock(mutex_);
    out_ << line;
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

RotatingFileSink::RotatingFileSink(std::filesystem::path path, Formatter format,
                                   std::uintmax_t max_bytes, int keep)
    : path_(std::move(path)), format_(std::move(format)), max_bytes_(max_bytes), keep_(keep) {
    if (max_bytes_ == 0 || keep_ < 1) {
        throw std::invalid_argument("a rotating log needs max_bytes and keep above 0");
    }
    out_.open(path_, std::ios::app);
    if (!out_.is_open()) throw std::runtime_error("cannot open log file " + path_.string());
    std::error_code ignored;
    const std::uintmax_t existing = std::filesystem::file_size(path_, ignored);
    size_ = ignored ? 0 : existing;  // appending continues the file's size
}

// [snippet:rotating-write]
// Writes one whole line, rotating first if needed. Throws (and the record
// is lost) if the rotation or the write fails; the log system counts it.
void RotatingFileSink::write(const Record& record) {
    const std::string line = format_(record) + '\n';  // formatted before the lock
    const std::lock_guard lock(mutex_);  // held through the rotation and the write
    // A closed file means the last write or rotation failed. Rotating
    // again starts a clean file, so a line cut short by a full disk ends
    // its file instead of running into the next line.
    // Otherwise rotate only if the file already holds something and this
    // line would take it past the limit. `size_ > 0` means an empty file
    // is never rotated: a line longer than the limit gets a file to itself.
    if (!out_.is_open() || (size_ > 0 && size_ + line.size() > max_bytes_)) rotate();
    write_line(out_, line);  // throws, and closes the file, if the line cannot be written
    size_ += line.size();    // reached only if the write worked
}

// Moves every file up one number and starts an empty app.log. Throws
// std::filesystem::filesystem_error if a rename (or a check) fails, or
// std::runtime_error if the new file cannot be opened; either way the
// file is left closed, so the next write calls rotate again.

void RotatingFileSink::rotate() {
    namespace fs = std::filesystem;
    out_.close();
    // rename replaces the file it moves onto, so the oldest simply goes.
    // If a rename throws, size_ is unchanged and the next write tries the
    // whole rotation again. If app.log is not there (an attempt moved it
    // and then could not open the new one, or someone deleted it), there
    // is nothing to move: just start the new file.
    if (fs::exists(path_)) {
        // Oldest first, counting down: with keep 3, .2 moves onto .3 (the
        // old .3 is gone), then .1 onto .2. Counting up instead would move
        // .1 onto .2 first and destroy .2 before it had moved.
        for (int n = keep_ - 1; n >= 1; --n) {
            if (fs::exists(numbered(n))) fs::rename(numbered(n), numbered(n + 1));
        }
        fs::rename(path_, numbered(1));  // the current file becomes .1
    }
    // trunc: open empty, removing anything already there.
    out_.open(path_, std::ios::trunc);
    if (!out_.is_open()) throw std::runtime_error("cannot open log file " + path_.string());
    size_ = 0;
}
// [/snippet:rotating-write]

std::filesystem::path RotatingFileSink::numbered(int n) const {
    return std::filesystem::path(path_.string() + '.' + std::to_string(n));
}

void RotatingFileSink::flush() {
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
