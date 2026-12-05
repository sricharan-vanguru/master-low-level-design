#pragma once

#include <array>
#include <chrono>
#include <optional>

#include "clock.hpp"
#include "piece.hpp"

namespace chess {

// A time control such as "5 minutes plus 2 seconds a move" (Fischer
// increment): each side starts with `base`, and `increment` is added to a
// side's time after each of its moves.
struct TimeControl {
    std::chrono::seconds base{0};
    std::chrono::seconds increment{0};
};

// [snippet:chess-clock]
// The two clocks of a chess clock, at most one running. It is a value
// that only does arithmetic on times it is given: it never reads a clock
// itself, so Game decides what "now" is and the tests can check every
// rule exactly.
//
// How it keeps time: left_ holds each side's time as it was when the
// running side's turn began, and turn_started_ says when that was. Time
// left now is left_ minus the time since turn_started_, for the running
// side only. Nothing ticks.
class ChessClock {
public:
    // Starts `first`'s clock at `now`. Throws std::invalid_argument if the
    // base time is not positive or the increment is negative.
    ChessClock(TimeControl control, Color first, TimePoint now);

    [[nodiscard]] TimeControl control() const { return control_; }
    // Whose clock is running; empty once stopped.
    [[nodiscard]] std::optional<Color> running() const { return running_; }
    // Time left for `color` at `now`, never below zero.
    [[nodiscard]] std::chrono::milliseconds remaining(Color color, TimePoint now) const;
    // True if the running side has no time left at `now` (reaching zero
    // exactly counts as out of time).
    [[nodiscard]] bool flag_fell(TimePoint now) const;

    // The running side has moved: charge it the time used, add the
    // increment, and start the other side's clock.
    void press(TimePoint now);
    // Stops both clocks (the game has ended), charging the running side.
    void stop(TimePoint now);
    // For undoing a move made by `mover`: charge the running side (if any)
    // the time it has used, take back the increment that move earned, and
    // start `mover`'s clock again. Time already spent thinking is not
    // given back to either side.
    void take_back(Color mover, TimePoint now);

private:
    [[nodiscard]] static std::size_t slot(Color color) { return color == Color::white ? 0 : 1; }
    void charge_running(TimePoint now);  // turns the running side's elapsed time into left_

    // The clock's own unit (nanoseconds with the usual libraries), so that
    // no time is lost to rounding as turns add up.
    using Duration = TimePoint::duration;

    TimeControl control_;
    std::array<Duration, 2> left_;  // [0] White, [1] Black
    std::optional<Color> running_;
    TimePoint turn_started_;
};
// [/snippet:chess-clock]

}  // namespace chess
