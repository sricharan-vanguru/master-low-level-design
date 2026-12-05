#pragma once

#include <chrono>
#include <stdexcept>

namespace atm {

// [snippet:clock]
// Where the ATM gets the time: for session timeouts and for the times in
// its journal. The tests and the demo pass ManualClock and move time by
// hand, so a timeout is checked to the second and nothing sleeps.
// TimePoint is a shorter name for "a moment on the wall clock". Taking
// one from another gives a duration, which is how a timeout is measured.
using TimePoint = std::chrono::system_clock::time_point;

// An interface: its one real function, now(), is `= 0` (pure virtual), so
// a bare Clock cannot be made; a class that derives from it supplies now().
// The Atm holds a `const Clock*` and never knows which clock it has.
class Clock {
public:
    // Virtual, so destroying a derived clock through a Clock is safe.
    virtual ~Clock() = default;
    [[nodiscard]] virtual TimePoint now() const = 0;

protected:
    // Protected: only derived classes can build or copy a Clock, so code
    // cannot copy a bare Clock and lose the derived part (slicing).
    Clock() = default;
    Clock(const Clock&) = default;
    Clock& operator=(const Clock&) = default;
};

// The real time, for a real machine. `final` says nothing derives from it.
class SystemClock final : public Clock {
public:
    [[nodiscard]] TimePoint now() const override { return std::chrono::system_clock::now(); }
};

// A clock that stands still until it is told to move: the time is
// whatever it was built with, plus every advance() since.
class ManualClock final : public Clock {
public:
    // `explicit` stops a TimePoint from turning into a ManualClock by
    // accident, for example when passed to a function.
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
