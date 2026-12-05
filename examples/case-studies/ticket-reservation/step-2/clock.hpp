#pragma once

#include <atomic>
#include <chrono>
#include <stdexcept>

namespace tickets {

// [snippet:clock]
// Where the service gets the time, to stamp a hold with its expiry and to
// decide later whether that expiry has passed. The tests and the demo pass
// ManualClock and move time by hand, so a five-minute hold is checked to the
// second and no test ever sleeps.
using TimePoint = std::chrono::system_clock::time_point;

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
// thread advances it while others read it, so the time is kept in a
// std::atomic: every read sees either the old time or the new one, never a
// torn value, and the read and the write are not a data race.
class ManualClock final : public Clock {
public:
    explicit ManualClock(TimePoint start) : ticks_(start.time_since_epoch().count()) {}

    [[nodiscard]] TimePoint now() const override {
        // Rebuild a time point from the stored tick count.
        return TimePoint{TimePoint::duration{ticks_.load()}};
    }

    // Throws std::invalid_argument for a negative step.
    void advance(std::chrono::seconds step) {
        if (step.count() < 0) throw std::invalid_argument("time only moves forward here");
        // += on a std::atomic is one indivisible read-add-write.
        ticks_ += std::chrono::duration_cast<TimePoint::duration>(step).count();
    }

private:
    std::atomic<TimePoint::rep> ticks_;
};
// [/snippet:clock]

}  // namespace tickets
