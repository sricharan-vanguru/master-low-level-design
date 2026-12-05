#pragma once

#include <chrono>
#include <stdexcept>

namespace locker {

// [snippet:clock]
// Where the locker bank gets the time: to stamp a deposit and to decide
// whether a pickup code has expired. The tests and the demo pass
// ManualClock and move time by hand, so expiry is checked to the second
// and nothing sleeps.
// TimePoint is a shorter name for "a moment on the wall clock". Adding a
// duration to one (deposit time + hold time) gives another moment.
using TimePoint = std::chrono::system_clock::time_point;

// An interface: its one real function, now(), is `= 0` (pure virtual), so
// a bare Clock cannot be made; a class that derives from it supplies now().
// The bank holds a `const Clock*` and never knows which clock it has.
class Clock {
public:
    // Virtual, so destroying a derived clock through a Clock is safe.
    virtual ~Clock() = default;
    [[nodiscard]] virtual TimePoint now() const = 0;

protected:
    // Protected: only derived classes can build or copy a Clock. Code that
    // holds two Clock references cannot assign one to the other, which
    // would copy only the Clock part of the derived objects (slicing).
    Clock() = default;
    Clock(const Clock&) = default;
    Clock& operator=(const Clock&) = default;
};

// The real time, for a real locker. `final` says nothing derives from it.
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

}  // namespace locker
