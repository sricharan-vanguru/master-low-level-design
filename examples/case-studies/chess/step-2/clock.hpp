#pragma once

#include <chrono>
#include <stdexcept>

namespace chess {

// [snippet:clock]
// Where a game gets the time. The game asks for "now" whenever a move,
// an undo, or a flag check happens; it never sleeps or runs a timer. The
// tests and the demo pass ManualClock and move time by hand, so a flag
// fall is checked to the millisecond. A steady clock is used because it
// never jumps backwards when the computer's wall clock is adjusted.
using TimePoint = std::chrono::steady_clock::time_point;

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
    [[nodiscard]] TimePoint now() const override { return std::chrono::steady_clock::now(); }
};

class ManualClock final : public Clock {
public:
    [[nodiscard]] TimePoint now() const override { return now_; }

    // Throws std::invalid_argument for a negative step.
    void advance(std::chrono::milliseconds step) {
        if (step.count() < 0) throw std::invalid_argument("time only moves forward here");
        now_ += step;
    }

private:
    TimePoint now_{};  // starts at the clock's epoch; only differences matter
};
// [/snippet:clock]

}  // namespace chess
