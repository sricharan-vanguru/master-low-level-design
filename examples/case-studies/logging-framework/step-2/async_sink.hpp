// A sink that hands records to its own thread, so the caller never waits
// for a slow destination.
#pragma once

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>

#include "record.hpp"
#include "sinks.hpp"

namespace logging {

// [snippet:async-sink]
struct AsyncStats {
    std::uint64_t accepted = 0;  // put in the queue
    std::uint64_t written = 0;   // written by the inner sink
    std::uint64_t failed = 0;    // the inner sink threw
    std::uint64_t dropped = 0;   // refused because the queue was full
    std::size_t high_water = 0;  // the most records ever waiting at once
    std::size_t waiting = 0;     // writers waiting for room right now
};

// A Decorator: it is a Sink, and it owns the Sink it passes records to.
// After construction only the worker thread calls inner->write.
class AsyncSink final : public Sink {
public:
    // capacity: how many records may wait (at least 1). When the queue is
    // full, a record below `wait_from` is dropped and counted; a record at
    // or above it waits for room.
    AsyncSink(std::unique_ptr<Sink> inner, std::size_t capacity,
              Level wait_from = Level::error);

    // Writes every record already accepted, then stops the worker. No
    // other thread may be calling write or flush by then.
    ~AsyncSink() override;

    void write(const Record& record) override;  // waits only as described above
    void flush() override;  // returns once every record accepted before it is written
    AsyncStats stats() const;

private:
    void run();

    const std::unique_ptr<Sink> inner_;
    const std::size_t capacity_;
    const Level wait_from_;

    mutable std::mutex mutex_;
    std::condition_variable has_work_;  // the worker waits here
    std::condition_variable progress_;  // writers wanting room, and flush, wait here
    std::deque<Record> queue_;
    AsyncStats stats_;
    bool closing_ = false;

    std::jthread worker_;  // started in the constructor body, once every member above exists
};
// [/snippet:async-sink]

}  // namespace logging
