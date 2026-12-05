#pragma once

#include <ostream>

#include "alarm_clock.hpp"

// [snippet:devices]
// The real parts. They depend on the interfaces in alarm_clock.hpp;
// the alarm clock does not know they exist.
// The real clock: now() reads std::chrono::system_clock and rounds down to
// a whole second. `final` means no class can derive from it; `override`
// asks the compiler to check that now() really replaces Clock::now().
class SystemClock final : public Clock {
public:
    [[nodiscard]] std::chrono::sys_seconds now() const override;
};

// Stands in for the speaker driver: writes to a stream it does not own.
// ring() prints "  bell: RING" and silence() prints "  bell: quiet".
class TerminalBell final : public Bell {
public:
    explicit TerminalBell(std::ostream& out) : out_{out} {}
    void ring() override;
    void silence() override;

private:
    std::ostream& out_;  // not owned; must outlive the bell
};
// [/snippet:devices]
