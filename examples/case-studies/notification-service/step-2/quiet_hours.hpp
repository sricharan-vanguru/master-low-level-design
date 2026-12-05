#pragma once

#include <chrono>
#include <optional>

#include "clock.hpp"

namespace notify {

// [snippet:quiet-hours]
// A daily period, in the user's own time, when texts and pushes wait.
// The times are minutes after local midnight. An end before the start
// means the period crosses midnight: {22h, 7h} is 22:00 to 07:00.
// The offset from UTC is fixed, so when the user's clocks change for
// daylight saving time the period is an hour off until the offset is
// updated.
// std::chrono::minutes holds a count of minutes, and 22h converts to it
// (1320 minutes) without loss. A plain value: copied freely.
struct QuietHours {
    std::chrono::minutes start{0};
    std::chrono::minutes end{0};
    std::chrono::minutes utc_offset{0};  // local time minus UTC: -5h for UTC-5
};

// Throws std::invalid_argument unless start and end are two different
// times within a day, and the offset is at most 14 hours either way.
void check(const QuietHours& quiet);

// The moment the quiet period ends, if `at` is inside one; otherwise
// nullopt. The start minute is inside the period; the end minute is not.
// The answer is always later than `at`. Expects quiet hours that pass
// check(), as Preferences::set_quiet_hours ensures.
[[nodiscard]] std::optional<TimePoint> quiet_until(const QuietHours& quiet, TimePoint at);
// [/snippet:quiet-hours]

}  // namespace notify
