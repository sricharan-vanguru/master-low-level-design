#pragma once

#include <chrono>
#include <stdexcept>

namespace cache {

// [snippet:clock]
// Where the cache gets the time. Production code passes SteadyClock;
// the tests and the demo pass ManualClock and move time forward by hand,
// so expiry is checked exactly and nothing sleeps.
// Clock is an interface: it has no data, and its one job, now(), is
// written by each kind of clock. The cache is handed a `const Clock&`,
// keeps a pointer to it, and never knows which kind it was given.
class Clock {
public:
    // A short name for "a moment in time", the steady clock's own type.
    // Both clocks below return this type, so they can stand in for each
    // other, and the cache can add a time to live to a moment and compare
    // moments, whichever clock it was given.
    using time_point = std::chrono::steady_clock::time_point;

    // Virtual, so that deleting a clock through a Clock pointer runs the
    // right destructor.
    virtual ~Clock() = default;
    // `= 0` makes this pure virtual: Clock has no answer of its own, and
    // every class derived from it must supply one. `const`: reading the
    // time does not change the clock.
    [[nodiscard]] virtual time_point now() const = 0;

protected:
    // Protected, so only a derived clock can create or copy the Clock
    // part. Outside code cannot copy a whole clock through a `Clock&`,
    // which would slice off the derived part (see the idiom reference).
    Clock() = default;
    Clock(const Clock&) = default;
    Clock& operator=(const Clock&) = default;
};

// A steady clock never goes back, even when someone changes the
// computer's date, so an age measured with it never comes out negative
// or jumps because of a date change.
class SteadyClock final : public Clock {
public:
    [[nodiscard]] time_point now() const override { return std::chrono::steady_clock::now(); }
};

// A clock for tests and the demo: time stands still until someone calls
// advance, so "29.999 s later" means exactly that. `final`: nothing can
// derive from it.
class ManualClock final : public Clock {
public:
    // Answers with the stored moment; only advance changes it.
    [[nodiscard]] time_point now() const override { return now_; }

    // Moves time forward by `step`, for example clock.advance(30s).
    // Throws std::invalid_argument for a negative step, and then leaves
    // the time unchanged.
    void advance(std::chrono::milliseconds step) {
        // count() is the raw number of milliseconds inside the duration.
        if (step.count() < 0) {
            throw std::invalid_argument("a steady clock never goes back");
        }
        now_ += step;  // a moment plus a length of time is a later moment
    }

private:
    // `{}` starts it at the clock's zero point (its epoch). The real date
    // does not matter: the cache only adds to moments and compares them.
    time_point now_{};  // the epoch; only differences matter
};
// [/snippet:clock]

}  // namespace cache
