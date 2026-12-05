#pragma once

#include <chrono>
#include <stdexcept>

namespace notify {

// [snippet:clock]
// Where the notifier gets the time. It is wall-clock time, because the
// delivery records are read by people ("sent at 14:02") and, later,
// because quiet hours are times of day. Production code passes
// SystemClock; the tests and the demo pass ManualClock and move time by
// hand, so retries are checked exactly and nothing sleeps.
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

// Not safe to advance while another thread reads it.
class ManualClock final : public Clock {
public:
    explicit ManualClock(TimePoint start) : now_(start) {}

    [[nodiscard]] TimePoint now() const override { return now_; }

    // Throws std::invalid_argument for a negative step.
    void advance(std::chrono::seconds step) {
        if (step.count() < 0) throw std::invalid_argument("time only moves forward here");
        now_ += step;
    }

private:
    TimePoint now_;
};
// [/snippet:clock]

}  // namespace notify
