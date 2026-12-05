#pragma once

#include <chrono>
#include <stdexcept>

namespace evict {

// [snippet:clock]
// Where the cache gets the time. Production code passes SteadyClock;
// the tests and the demo pass ManualClock and move time forward by hand,
// so expiry is checked exactly and nothing sleeps.
//
// An interface with one question, now(). The cache holds a `const Clock&`
// and never knows which clock it has.
class Clock {
public:
    // A point in time as std::chrono::steady_clock measures it. Both
    // clocks below return this type, so the cache can mix their times
    // with durations such as 30min or 100ms.
    using time_point = std::chrono::steady_clock::time_point;

    virtual ~Clock() = default;
    [[nodiscard]] virtual time_point now() const = 0;

    // Protected, as in EvictionPolicy: a Clock cannot be copied through a
    // base-class reference, which would slice it.
protected:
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

// A clock that moves only when advance is called. A test can stop at
// exactly 99 ms, then at exactly 100 ms, which a real clock cannot do.
class ManualClock final : public Clock {
public:
    [[nodiscard]] time_point now() const override { return now_; }

    // Throws std::invalid_argument for a negative step, and then the time
    // is unchanged. Any duration that converts to milliseconds without
    // loss can be passed, so advance(29min) works. Not safe to call while
    // another thread calls now().
    void advance(std::chrono::milliseconds step) {
        if (step.count() < 0) {
            throw std::invalid_argument("a steady clock never goes back");
        }
        now_ += step;
    }

private:
    time_point now_{};  // the epoch; only differences matter
};
// [/snippet:clock]

}  // namespace evict
