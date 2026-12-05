// Where records go: the Sink interface and the plain sinks.
#pragma once

#include <cstddef>
#include <fstream>
#include <mutex>
#include <ostream>
#include <string>
#include <vector>

#include "format.hpp"
#include "record.hpp"

namespace logging {

// [snippet:sink]
// Somewhere records go: the console, a file, memory, a queue. The log
// system holds every sink through this interface, so it never needs to
// know which kind it has. A class with `= 0` functions (pure virtual) is
// abstract: you cannot make a plain Sink, only a class derived from it
// that supplies write and flush.
class Sink {
public:
    Sink() = default;
    // A sink holds a mutex, a stream, or a thread: copying one would make
    // no sense, so copying is forbidden (= delete).
    Sink(const Sink&) = delete;
    Sink& operator=(const Sink&) = delete;
    // virtual, so destroying a sink through a Sink pointer (as the
    // unique_ptr in a Route does) runs the derived class's destructor too.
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
