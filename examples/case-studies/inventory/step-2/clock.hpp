#pragma once

#include <atomic>
#include <chrono>
#include <stdexcept>

namespace inventory {

// [snippet:clock]
// Where the inventory gets the time, to decide whether a batch has expired.
// The tests and the demo pass a ManualClock and move it by hand, so "the day
// the milk expires" is checked exactly and no test ever sleeps.
using TimePoint = std::chrono::system_clock::time_point;
// A calendar day (UTC). An expiry date is a Date; a batch counts as expired
// from the first moment of that day.
using Date = std::chrono::sys_days;

class Clock {
public:
    virtual ~Clock() = default;
    [[nodiscard]] virtual TimePoint now() const = 0;

protected:
    Clock() = default;
    Clock(const Clock&) = default;
    Clock& operator=(const Clock&) = default;
};

class SystemClock final : public Clock {
public:
    [[nodiscard]] TimePoint now() const override { return std::chrono::system_clock::now(); }
};

// A clock that moves only when advance is called. In the thread tests one
// thread may advance it while others read it, so the time is kept in a
// std::atomic: every read sees the old time or the new one, never a torn
// value, and the read and the write are not a data race.
class ManualClock final : public Clock {
public:
    explicit ManualClock(TimePoint start) : ticks_(start.time_since_epoch().count()) {}

    [[nodiscard]] TimePoint now() const override {
        // Rebuild a time point from the stored tick count.
        return TimePoint{TimePoint::duration{ticks_.load()}};
    }

    // Throws std::invalid_argument for a negative step.
    void advance(std::chrono::hours step) {
        if (step.count() < 0) throw std::invalid_argument("time only moves forward here");
        // += on a std::atomic is one indivisible read-add-write.
        ticks_ += std::chrono::duration_cast<TimePoint::duration>(step).count();
    }

private:
    std::atomic<TimePoint::rep> ticks_;
};
// [/snippet:clock]

}  // namespace inventory
