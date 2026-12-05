#include "devices.hpp"

std::chrono::sys_seconds SystemClock::now() const {
    return std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
}

void TerminalBell::ring() { out_ << "  bell: RING\n"; }
void TerminalBell::silence() { out_ << "  bell: quiet\n"; }
