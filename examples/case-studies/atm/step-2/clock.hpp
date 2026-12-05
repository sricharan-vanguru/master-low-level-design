#pragma once

#include <chrono>
#include <stdexcept>

namespace atm {

// [snippet:clock]
// Where the ATM gets the time: for session timeouts and for the times in
// its journal. The tests and the demo pass ManualClock and move time by
// hand, so a timeout is checked to the second and nothing sleeps.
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

}  // namespace atm
