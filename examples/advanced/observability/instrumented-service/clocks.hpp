#pragma once

#include "quote.hpp"

#include <atomic>
#include <chrono>

namespace shipping {

// [snippet:clocks]
// The real clock. steady_clock never goes backwards, unlike the system
// clock, so it is the right one for measuring how long something took.
class SteadyClock final : public Clock {
public:
    [[nodiscard]] std::chrono::steady_clock::time_point now() const override {
        return std::chrono::steady_clock::now();
    }
};

// A clock that moves only when told to, for tests and for a demo whose
// output must be the same on every run. Safe to read and advance from
// several threads.
//
// The time is stored as a plain number of clock ticks since the clock's
// starting point. It starts at 0 and only advance() changes it, so two
// readings with no advance() between them are exactly equal, and a
// duration measured across advance(40ms) is exactly 40 ms.
class ManualClock final : public Clock {
public:
    // Turns the tick count back into a time point: first a duration of
    // that many ticks, then the time point that far after the start.
    // load() reads the atomic number safely while another thread may be
    // changing it.
    [[nodiscard]] std::chrono::steady_clock::time_point now() const override {
        return std::chrono::steady_clock::time_point(
            std::chrono::steady_clock::duration(ticks_.load()));
    }
    // Moves the clock forward. by.count() is the step in ticks; += on a
    // std::atomic is one indivisible add, so two threads advancing at once
    // never lose a step.
    void advance(std::chrono::steady_clock::duration by) noexcept { ticks_ += by.count(); }

private:
    // rep is the number type steady_clock uses to count ticks.
    std::atomic<std::chrono::steady_clock::rep> ticks_{0};
};
// [/snippet:clocks]

}  // namespace shipping
