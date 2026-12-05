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
void AsyncSink::write(const Record& record) {
    Record copy = record;  // the allocation happens before the lock
    std::unique_lock lock(mutex_);
    if (queue_.size() >= capacity_) {
        if (record.level < wait_from_) {
            ++stats_.dropped;
            return;
        }
        ++stats_.waiting;
        progress_.wait(lock, [&] { return queue_.size() < capacity_; });
        --stats_.waiting;
    }
    queue_.push_back(std::move(copy));
    ++stats_.accepted;
    stats_.high_water = std::max(stats_.high_water, queue_.size());
    lock.unlock();
    has_work_.notify_one();
}
// [/snippet:async-write]

// [snippet:async-run]
void AsyncSink::run() {
    std::unique_lock lock(mutex_);
    for (;;) {
        has_work_.wait(lock, [&] { return !queue_.empty() || closing_; });
        if (queue_.empty()) return;  // closing, and everything accepted is written

        Record next = std::move(queue_.front());
        queue_.pop_front();
        lock.unlock();
        progress_.notify_all();  // room for one more

        bool ok = true;
        try {
            inner_->write(next);  // the slow part, outside the lock
        } catch (...) {
            ok = false;  // counted; the worker carries on with the next record
        }

        lock.lock();
        ++(ok ? stats_.written : stats_.failed);
        progress_.notify_all();  // for flush
    }
}
// [/snippet:async-run]

// [snippet:async-flush]
void AsyncSink::flush() {
    std::unique_lock lock(mutex_);
    const std::uint64_t target = stats_.accepted;
    progress_.wait(lock, [&] { return stats_.written + stats_.failed >= target; });
    lock.unlock();
    inner_->flush();  // safe beside the worker: every sink is thread safe
}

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
