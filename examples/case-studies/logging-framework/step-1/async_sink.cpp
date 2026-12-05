#include "async_sink.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace logging {

AsyncSink::AsyncSink(std::unique_ptr<Sink> inner, std::size_t capacity, Level wait_from)
    : inner_(std::move(inner)), capacity_(capacity), wait_from_(wait_from) {
    if (!inner_) throw std::invalid_argument("an async sink needs a sink to write to");
    if (capacity_ == 0) throw std::invalid_argument("an async sink needs room for a record");
    worker_ = std::jthread([this] { run(); });
}

// [snippet:async-write]
// Called by any thread that logs. Puts a copy of the record in the queue
// and returns without writing it. If the queue is full: a record below
// wait_from_ is dropped (counted, and write returns at once); a record at
// or above it waits until the worker makes room. Throws only if memory
// runs out, copying the record or growing the queue.
void AsyncSink::write(const Record& record) {
    // The caller's record is gone once write returns, so the queue needs
    // its own copy. Copying allocates the strings, which is done before
    // the lock so other threads are not kept waiting for it.
    Record copy = record;  // the allocation happens before the lock
    // unique_lock, not lock_guard, because a condition variable's wait
    // must be able to unlock and relock it, and because it is unlocked
    // by hand below.
    std::unique_lock lock(mutex_);
    if (queue_.size() >= capacity_) {
        if (record.level < wait_from_) {
            ++stats_.dropped;
            return;  // `lock` is destroyed here, which unlocks the mutex
        }
        ++stats_.waiting;
        // wait(lock, condition) unlocks the mutex while it sleeps, and
        // relocks it before checking the condition again, so the worker can
        // take the lock and pop. It returns only when the condition is
        // true, which also covers a wake-up that nothing asked for.
        progress_.wait(lock, [&] { return queue_.size() < capacity_; });
        --stats_.waiting;
    }
    // std::move hands the copy's strings to the queue instead of copying
    // them a second time; `copy` is not used again.
    queue_.push_back(std::move(copy));
    ++stats_.accepted;
    stats_.high_water = std::max(stats_.high_water, queue_.size());
    // Unlock before waking the worker, so it does not wake up only to
    // find the mutex still held.
    lock.unlock();
    has_work_.notify_one();  // one worker, so waking one is enough
}
// [/snippet:async-write]

// [snippet:async-run]
// The worker thread's whole life: started by the constructor, it loops
// until the destructor sets closing_ and the queue is empty. Each turn of
// the loop takes the oldest record, writes it with the mutex unlocked,
// then relocks to count the result. It never throws: a failed write is
// caught and counted, and the loop goes on.
void AsyncSink::run() {
    std::unique_lock lock(mutex_);  // held except while waiting and around the write
    for (;;) {  // a loop with no condition; the only way out is the return
        // Sleep, with the mutex unlocked, until there is a record or the
        // sink is closing; wake holding the mutex again.
        has_work_.wait(lock, [&] { return !queue_.empty() || closing_; });
        if (queue_.empty()) return;  // closing, and everything accepted is written

        // Move the oldest record out of the queue into a local variable, so
        // it can be written after the mutex is released. The moved-from
        // front element is then removed.
        Record next = std::move(queue_.front());
        queue_.pop_front();
        lock.unlock();  // from here, writers can push again while we write
        progress_.notify_all();  // room for one more

        bool ok = true;  // did the inner sink write it?
        try {
            inner_->write(next);  // the slow part, outside the lock
        } catch (...) {
            ok = false;  // counted; the worker carries on with the next record
        }

        lock.lock();  // the counters are shared, so count under the lock
        // `?:` picks which counter, written or failed, and ++ adds one to it.
        ++(ok ? stats_.written : stats_.failed);
        progress_.notify_all();  // for flush
    }  // back to the top with the mutex held, as wait expects
}
// [/snippet:async-run]

// [snippet:async-flush]
// Waits until every record accepted before the call has been handled by
// the worker (written or failed), then flushes the inner sink. Records
// accepted after the call started are not waited for, so a flush cannot
// be kept waiting forever by threads that go on logging. May throw what
// the inner sink's flush throws.
void AsyncSink::flush() {
    std::unique_lock lock(mutex_);
    // Records are handled in queue order, so once written + failed reaches
    // the accepted count seen now, every one of those records is done.
    const std::uint64_t target = stats_.accepted;
    progress_.wait(lock, [&] { return stats_.written + stats_.failed >= target; });
    lock.unlock();
    inner_->flush();  // safe beside the worker: every sink is thread safe
}

// Stops the worker without losing anything it accepted. closing_ is set
// under the lock (the worker reads it under the same lock); the extra
// braces make the lock_guard end before the notify.
AsyncSink::~AsyncSink() {
    {
        const std::lock_guard lock(mutex_);
        closing_ = true;
    }
    has_work_.notify_one();
    worker_.join();  // the worker drains the queue before it returns
    try {
        inner_->flush();
    } catch (...) {
        // A destructor must not throw; there is nowhere left to report it.
    }
}
// [/snippet:async-flush]

AsyncStats AsyncSink::stats() const {
    const std::lock_guard lock(mutex_);
    return stats_;
}

}  // namespace logging
