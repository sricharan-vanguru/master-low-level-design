#include "quiet_hours.hpp"

#include <stdexcept>

namespace notify {

void check(const QuietHours& quiet) {
    using namespace std::chrono;
    const auto in_a_day = [](minutes m) { return m >= 0min && m < 24h; };
    if (!in_a_day(quiet.start) || !in_a_day(quiet.end) || quiet.start == quiet.end) {
        throw std::invalid_argument("quiet hours need a start and a different end, within a day");
    }
    if (abs(quiet.utc_offset) > 14h) throw std::invalid_argument("a UTC offset is at most 14 hours");
}

// [snippet:quiet-until]
// Works on the user's local clock: find their date and time of day, see
// which of three cases applies, build the end time on their clock, and
// turn it back into UTC.
std::optional<TimePoint> quiet_until(const QuietHours& quiet, TimePoint at) {
    using namespace std::chrono;  // lets the body write days, minutes, floor, sys_days
    // Shift the UTC time by the offset, so that its date and time of day
    // read as the user's local ones. Shift back before returning.
    const TimePoint local = at + quiet.utc_offset;
    // floor<days> rounds down to midnight at the start of that day. A
    // sys_days is such a midnight, counted in whole days.
    const sys_days today = floor<days>(local);
    // Time since that midnight, rounded down to whole minutes: 04:00:30
    // becomes 240 minutes.
    const minutes time_of_day = floor<minutes>(local - today);

    sys_time<minutes> end;  // a point in time counted in minutes, set by each quiet branch
    if (quiet.start < quiet.end) {  // within one day, such as 13:00 to 14:00
        if (time_of_day < quiet.start || time_of_day >= quiet.end) return std::nullopt;
        end = today + quiet.end;
    } else if (time_of_day >= quiet.start) {  // across midnight, before it
        end = today + days{1} + quiet.end;
    } else if (time_of_day < quiet.end) {  // across midnight, after it
        end = today + quiet.end;
    } else {
        return std::nullopt;
    }
    // Undo the shift: the end on the user's clock, back in UTC. The
    // minutes convert exactly to the clock's finer units.
    return TimePoint{end - quiet.utc_offset};
}
// [/snippet:quiet-until]

}  // namespace notify
