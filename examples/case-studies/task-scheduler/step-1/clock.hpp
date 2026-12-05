#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <stdexcept>
#include <utility>

namespace sched {

// [snippet:clock]
// The scheduler's time. It is a steady clock: it never jumps backwards when someone changes
// the computer's wall-clock time, which is what a "run in 5 seconds" needs. Its time points
// count from the clock's own start, so the demo can print "t=5s".
using TimePoint = std::chrono::steady_clock::time_point;
using Duration = std::chrono::steady_clock::duration;

// Where the scheduler gets the time, and how it sleeps until a time arrives.
//   now          the current time.
//   wait_until   called by a worker that holds `lock` (the scheduler's lock): sleep on `wake`,
//                with the lock released while asleep, until `wake` is notified or the time
//                reaches `deadline`. It may return early; the caller always checks again.
//   add_waker    registers a function the clock calls each time its time jumps forward, and
//                returns an id for remove_waker. A real clock never jumps, so it never calls
//                the function: its wait_until simply times out at the deadline.
class Clock {
public:
    using Waker = std::function<void()>;

    virtual ~Clock() = default;
    [[nodiscard]] virtual TimePoint now() const = 0;
    virtual void wait_until(std::unique_lock<std::mutex>& lock, std::condition_variable& wake,
                            TimePoint deadline) const = 0;
    [[nodiscard]] virtual std::uint64_t add_waker(Waker waker) = 0;
    virtual void remove_waker(std::uint64_t id) noexcept = 0;

protected:
    Clock() = default;
    Clock(const Clock&) = default;
    Clock& operator=(const Clock&) = default;
};

// The real clock, for production. The tests do not use it to wait, because that would mean
// sleeping for real time.
class SystemClock final : public Clock {
public:
    [[nodiscard]] TimePoint now() const override { return std::chrono::steady_clock::now(); }

    void wait_until(std::unique_lock<std::mutex>& lock, std::condition_variable& wake,
                    TimePoint deadline) const override {
        // A timed wait: returns when notified or when the deadline passes. Its result (timed
        // out or not) does not matter, because the caller looks at the time again anyway.
        static_cast<void>(wake.wait_until(lock, deadline));
    }

    // Time moves by itself here, so there is nothing to call.
    [[nodiscard]] std::uint64_t add_waker(Waker) override { return 0; }
    void remove_waker(std::uint64_t) noexcept override {}
};

// A clock that moves only when advance is called, so a test decides exactly when each task
// is due and never sleeps. advance may be called from any thread, including from a task.
class ManualClock final : public Clock {
public:
    [[nodiscard]] TimePoint now() const override {
        // Rebuild a time point from the stored tick count.
        return TimePoint{Duration{ticks_.load()}};
    }

    // Nothing moves this clock while a worker sleeps except advance, and advance notifies
    // every waiter through the wakers. So the deadline is not needed: wait for a notify.
    void wait_until(std::unique_lock<std::mutex>& lock, std::condition_variable& wake,
                    TimePoint /*deadline*/) const override {
        wake.wait(lock);
    }

    [[nodiscard]] std::uint64_t add_waker(Waker waker) override {
        std::lock_guard guard(mutex_);
        // emplace may throw std::bad_alloc; then nothing has changed, because next_id_ is
        // only increased after it succeeds.
        wakers_.emplace(next_id_, std::move(waker));
        return next_id_++;
    }

    void remove_waker(std::uint64_t id) noexcept override {
        std::lock_guard guard(mutex_);
        wakers_.erase(id);
    }

    // Moves the time forward by `step`, then calls every waker. Throws std::invalid_argument
    // for a negative step. The wakers are called with this clock's mutex held, so a
    // remove_waker waits for a waker that is being called to return: once remove_waker has
    // returned, that waker is never called again and its owner may be destroyed.
    void advance(Duration step) {
        if (step < Duration::zero()) throw std::invalid_argument("time only moves forward");
        // The new time is stored before any waker runs, so a woken worker sees it.
        // += on a std::atomic is one indivisible read-add-write.
        ticks_ += step.count();
        std::lock_guard guard(mutex_);
        for (const auto& entry : wakers_) entry.second();
    }

private:
    // In the thread tests one thread advances the clock while workers read it, so the time is
    // a std::atomic: a read sees the old time or the new one, never a torn value.
    std::atomic<Duration::rep> ticks_{0};
    std::mutex mutex_;                         // guards wakers_ and next_id_
    std::map<std::uint64_t, Waker> wakers_;
    std::uint64_t next_id_ = 1;
};
// [/snippet:clock]

}  // namespace sched
