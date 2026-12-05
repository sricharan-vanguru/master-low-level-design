#pragma once

#include <chrono>
#include <cstdint>
#include <stdexcept>

namespace ratelimit {

// [snippet:clock]
// Where the limiter gets the time. Production code passes SteadyClock; the
// tests and the demo pass ManualClock and move time forward by hand, so a
// test can say "499 ms later" and check that a request is still refused,
// without sleeping and without a result that depends on how fast the
// machine is.
// The limiter is handed a `const Clock&`, keeps a pointer to it, and never
// knows which kind of clock it was given.
class Clock {
public:
    // "A moment in time", the steady clock's own type. Both clocks below
    // return it, so either can stand in for the other.
    using time_point = std::chrono::steady_clock::time_point;

    // Virtual, so that deleting a clock through a Clock pointer runs the
    // right destructor.
    virtual ~Clock() = default;
    // `= 0`: every kind of clock must supply its own answer. `const`:
    // reading the time does not change the clock.
    [[nodiscard]] virtual time_point now() const = 0;

protected:
    // Only a derived clock can create or copy the Clock part, so outside
    // code cannot slice a clock by copying it through a `Clock&`.
    Clock() = default;
    Clock(const Clock&) = default;
    Clock& operator=(const Clock&) = default;
};

// A steady clock never goes back, even when someone changes the computer's
// date, so a gap measured with it is never negative. Safe to call from
// several threads at once.
class SteadyClock final : public Clock {
public:
    [[nodiscard]] time_point now() const override { return std::chrono::steady_clock::now(); }
};

// A clock for tests and the demo: time stands still until someone calls
// advance. Reading it from several threads at once is safe, because
// reading changes nothing; calling advance while another thread reads it
// is a data race, so the threaded tests set the time first and only then
// start their threads.
class ManualClock final : public Clock {
public:
    [[nodiscard]] time_point now() const override { return now_; }

    // Moves time forward by `step`, for example clock.advance(500ms).
    // Throws std::invalid_argument for a negative step, and then leaves the
    // time unchanged: a steady clock never goes back.
    void advance(std::chrono::milliseconds step) {
        if (step.count() < 0) {
            throw std::invalid_argument("a steady clock never goes back");
        }
        now_ += step;
    }

private:
    // `{}` starts at the clock's zero point. The real date does not matter:
    // the limiter only subtracts one moment from another.
    time_point now_{};
};

// The clock's time as a whole number of milliseconds since its zero point.
// The limiter does all of its arithmetic on these plain integers.
// std::chrono::floor rounds down to whole milliseconds; any part of a
// millisecond is not lost, it simply counts once the next millisecond
// starts, because the limiter remembers the time it last looked, not how
// much time it added.
[[nodiscard]] inline std::int64_t now_ms(const Clock& clock) {
    return std::chrono::floor<std::chrono::milliseconds>(clock.now().time_since_epoch()).count();
}
// [/snippet:clock]

}  // namespace ratelimit
