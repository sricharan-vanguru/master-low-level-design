#pragma once

#include <string>
#include <vector>

#include "alarm_clock.hpp"

// [snippet:fakes]
// Test doubles: a clock that only moves when told to, and a bell that
// writes down what it was asked to do.

// A clock that only moves when told to, so a test can jump straight to
// "Monday 06:59" or "Saturday" without waiting. It starts at `start`,
// and now() returns the same time until advance() is called.
class FakeClock final : public Clock {
public:
    explicit FakeClock(std::chrono::sys_seconds start) : now_{start} {}
    [[nodiscard]] std::chrono::sys_seconds now() const override { return now_; }
    // Moves time forward. std::chrono::seconds accepts 1min, 9min, or
    // days{5} as well: chrono converts them to seconds exactly.
    void advance(std::chrono::seconds by) { now_ += by; }

private:
    std::chrono::sys_seconds now_;
};

// A bell that rings nothing: each call adds a word to a log, so a test
// can check afterwards exactly what the alarm clock asked for and in what
// order, for example Log{"ring", "silence"}.
class RecordingBell final : public Bell {
public:
    // The log is owned by the caller, so it can still be read after the
    // alarm clock (which owns this bell) has gone.
    explicit RecordingBell(std::vector<std::string>& log) : log_{log} {}
    // emplace_back adds a new std::string, built from "ring", to the end.
    void ring() override { log_.emplace_back("ring"); }
    void silence() override { log_.emplace_back("silence"); }

private:
    std::vector<std::string>& log_;  // not owned
};
// [/snippet:fakes]
