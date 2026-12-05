#include "chess_clock.hpp"

#include <algorithm>
#include <stdexcept>

namespace chess {

ChessClock::ChessClock(TimeControl control, Color first, TimePoint now)
    : control_(control), left_{control.base, control.base}, running_(first), turn_started_(now) {
    if (control.base.count() <= 0) throw std::invalid_argument("the base time must be positive");
    if (control.increment.count() < 0) throw std::invalid_argument("the increment cannot be negative");
}

// [snippet:clock-arithmetic]
std::chrono::milliseconds ChessClock::remaining(Color color, TimePoint now) const {
    Duration left = left_[slot(color)];
    if (running_ == color) left -= now - turn_started_;  // only the running side's time moves
    left = std::max(left, Duration::zero());
    // Whole milliseconds, rounded down: 1.9 ms left shows as 1 ms.
    return std::chrono::duration_cast<std::chrono::milliseconds>(left);
}

bool ChessClock::flag_fell(TimePoint now) const {
    if (!running_) return false;  // stopped clocks never run out
    return now - turn_started_ >= left_[slot(*running_)];
}

void ChessClock::charge_running(TimePoint now) {
    if (!running_) return;
    Duration& left = left_[slot(*running_)];
    left = std::max(left - (now - turn_started_), Duration::zero());
    turn_started_ = now;
}

void ChessClock::press(TimePoint now) {
    if (!running_) return;  // nothing to press once stopped
    const Color mover = *running_;
    charge_running(now);
    left_[slot(mover)] += control_.increment;
    running_ = opposite(mover);
}

void ChessClock::stop(TimePoint now) {
    charge_running(now);
    running_.reset();
}

// The undo policy in one place: the increment earned by the undone move
// is removed; thinking time already used stays used, for both sides.
void ChessClock::take_back(Color mover, TimePoint now) {
    charge_running(now);
    Duration& left = left_[slot(mover)];
    // Duration(...) turns the increment's seconds into the clock's unit;
    // std::max keeps the time from going below zero.
    left = std::max(left - Duration(control_.increment), Duration::zero());
    running_ = mover;
    turn_started_ = now;
}
// [/snippet:clock-arithmetic]

}  // namespace chess
