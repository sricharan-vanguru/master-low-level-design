// Where records go: the Sink interface and the plain sinks.
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>

#include <mutex>
#include <ostream>
#include <string>
#include <vector>

#include "format.hpp"
#include "record.hpp"

namespace logging {

// [snippet:sink]
class Sink {
public:
    Sink() = default;
    Sink(const Sink&) = delete;
    Sink& operator=(const Sink&) = delete;
    virtual ~Sink() = default;

    // Contract for every sink:
    // - write and flush may be called from several threads at once, so a
    //   sink protects its own state;
    // - write puts the whole line in its destination or throws; when it
    //   throws, part of the line may be there already (a disk that filled
    //   up mid-line), and a later write may work again;
    // - a sink never logs through the log system it serves.
    virtual void write(const Record& record) = 0;
    virtual void flush() = 0;
};
// [/snippet:sink]

// [snippet:stream-sink]
// Writes lines to a stream it does not own, such as std::cerr. The
// stream must outlive the sink.
class StreamSink final : public Sink {
public:
    StreamSink(std::ostream& out, Formatter format);
    void write(const Record& record) override;
    void flush() override;

private:
    std::mutex mutex_;  // one line at a time, so lines never interleave
    std::ostream& out_;
    Formatter format_;
};
// [/snippet:stream-sink]

// [snippet:file-sink]
// Appends lines to a file it owns. Each line is flushed as it is
// written, so a failure (a full disk, for example) is reported by the
// write whose line it was, not by some later one; an AsyncSink in front
// keeps that cost off the callers' threads. After a failure the file is
// closed, and the next write opens it again, so a disk that has room
// again is used again. Throws std::runtime_error from the constructor if
// the file cannot be opened, and from write if the line cannot be
// written or the file cannot be opened again.
class FileSink final : public Sink {
public:
    FileSink(const std::string& path, Formatter format);
    void write(const Record& record) override;
    void flush() override;

private:
    std::mutex mutex_;
    const std::string path_;
    std::ofstream out_;
    Formatter format_;
};
// [/snippet:file-sink]

// [snippet:rotating-sink]
// Step 2. Like FileSink, but a file never grows past max_bytes unless one
// line is longer than that. Before a line that would not fit, the files
// move up: app.log.(keep-1) becomes app.log.keep (the old app.log.keep is
// deleted), ..., app.log becomes app.log.1, and a new app.log is started.
// At most keep old files remain. Lines are flushed one by one, as in
// FileSink. Throws std::invalid_argument if max_bytes or keep is 0, and
// std::runtime_error as FileSink does. A write or a rotation that fails
// throws from write and leaves the file closed: that record is lost, and
// the next write rotates, so it starts a clean file.
class RotatingFileSink final : public Sink {
public:
    // Opens path for appending and counts the bytes already in it, so a
    // restarted program keeps to the same limit. std::uintmax_t is the
    // largest unsigned integer type, the type std::filesystem uses for
    // file sizes.
    RotatingFileSink(std::filesystem::path path, Formatter format, std::uintmax_t max_bytes,
                     int keep);
    void write(const Record& record) override;
    void flush() override;

private:
    std::filesystem::path numbered(int n) const;  // app.log.n
    void rotate();                                // called with mutex_ held

    std::mutex mutex_;  // guards out_ and size_: one write or rotation at a time
    const std::filesystem::path path_;
    Formatter format_;
    const std::uintmax_t max_bytes_;
    const int keep_;
    std::ofstream out_;  // the current file; closed after a failure
    std::uintmax_t size_ = 0;  // bytes in the current file
};
// [/snippet:rotating-sink]


// [snippet:memory-sink]
// Records kept in memory, for tests and the demo. The Captured object is
// owned by the caller and must outlive the sink; the sink only adds to it.
class Captured {
public:
    void add(const Record& record);
    std::vector<Record> records() const;      // a copy, taken under the lock
    std::vector<std::string> messages() const;
    std::size_t size() const;

private:
    mutable std::mutex mutex_;
    std::vector<Record> records_;
};

class MemorySink final : public Sink {
public:
    explicit MemorySink(Captured& into) : into_(into) {}
    void write(const Record& record) override { into_.add(record); }
    void flush() override {}

private:
    Captured& into_;
};
// [/snippet:memory-sink]

}  // namespace logging
