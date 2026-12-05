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
// Counters an AsyncSink keeps, so a test or an operator can see what
// happened to the records. stats() returns a copy of all six, taken under
// the lock, so the numbers agree with each other. Once the worker has
// finished every accepted record, accepted == written + failed; dropped
// records were never accepted.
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
// write copies the record into a bounded queue and returns; a background
// thread (the worker) takes records off the queue in order and writes
// them to the inner sink. `final` means no class may derive from it.
class AsyncSink final : public Sink {
public:
    // capacity: how many records may wait (at least 1). When the queue is
    // full, a record below `wait_from` is dropped and counted; a record at
    // or above it waits for room. Takes ownership of `inner` (the caller
    // passes it with std::move). Throws std::invalid_argument if inner is
    // null or capacity is 0. Starts the worker thread.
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

    const std::unique_ptr<Sink> inner_;  // owned; destroyed with the AsyncSink
    const std::size_t capacity_;
    const Level wait_from_;

    // One mutex guards queue_, stats_, and closing_ (the condition
    // variables need no guard of their own). `mutable` lets the const
    // function stats() lock it.
    mutable std::mutex mutex_;
    std::condition_variable has_work_;  // the worker waits here
    std::condition_variable progress_;  // writers wanting room, and flush, wait here
    std::deque<Record> queue_;  // oldest at the front; never more than capacity_
    AsyncStats stats_;
    bool closing_ = false;  // set by the destructor: finish the queue, then stop

    // std::jthread is a thread object that joins (waits for its thread to
    // finish) when it is destroyed, so it can never be left running. It
    // is declared last, so it would be the first member destroyed; the
    // destructor joins it explicitly before that anyway.
    std::jthread worker_;  // started in the constructor body, once every member above exists
};
// [/snippet:async-sink]

}  // namespace logging
