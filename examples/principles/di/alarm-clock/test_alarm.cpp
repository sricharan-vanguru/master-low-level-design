#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "alarm_clock.hpp"
#include "fakes.hpp"
#include "lld_test.hpp"

using namespace std::chrono;
using namespace std::chrono_literals;
using Log = std::vector<std::string>;

namespace {
const sys_seconds monday_0659 = sys_days{2026y / November / 16} + 6h + 59min;
const sys_seconds saturday_0659 = sys_days{2026y / November / 21} + 6h + 59min;
}  // namespace

// [snippet:tests]
// The tests use two fixed start times, defined above this snippet:
// monday_0659 (Monday 16 November 2026, 06:59) and saturday_0659 (Saturday
// 21 November 2026, 06:59). Log is std::vector<std::string>, the list of
// words a RecordingBell writes. Every test builds its own clock, log, and
// alarm clock, wakes at 7h, and then moves the fake clock by hand.
//
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from
// the site's small test header, lld_test.hpp.

// A clock passed by name is accepted; a temporary one is refused at compile time.
// static_assert is checked by the compiler, not when the tests run: if the
// condition is false, the file does not compile. is_constructible_v asks
// "could an AlarmClock be built from these argument types?". FakeClock&
// stands for a named clock; plain FakeClock stands for a temporary, which
// picks the deleted `const Clock&&` constructor, so the answer is no.
static_assert(std::is_constructible_v<AlarmClock, FakeClock&, std::unique_ptr<Bell>, minutes>);
static_assert(!std::is_constructible_v<AlarmClock, FakeClock, std::unique_ptr<Bell>, minutes>);

// The basic rule, on both sides of the edge: quiet at 06:59, rings at 07:00.
// `log == Log{"ring"}` compares the whole vector: exactly one entry, "ring".
LLD_TEST(rings_at_the_wake_time_on_a_weekday) {
    FakeClock clock{monday_0659};
    Log log;
    AlarmClock alarm{clock, std::make_unique<RecordingBell>(log), 7h};
    alarm.tick();
    LLD_CHECK(log.empty());  // 6:59, not yet
    clock.advance(1min);
    alarm.tick();
    LLD_CHECK(log == Log{"ring"});
}

// Saturday 07:59, long after the wake time: no ring.
LLD_TEST(stays_quiet_at_the_weekend) {
    FakeClock clock{saturday_0659};
    Log log;
    AlarmClock alarm{clock, std::make_unique<RecordingBell>(log), 7h};
    clock.advance(1h);
    alarm.tick();
    LLD_CHECK(log.empty());
}

// Starts at 07:00, rings, is stopped; two hours later it is still quiet.
// The next day (Tuesday 09:00) it rings again: "once a day", not "once".
// The extra brackets around Log{...} are needed because the comma inside
// the braces would otherwise split the macro's argument in two.
LLD_TEST(rings_once_a_day) {
    FakeClock clock{monday_0659 + 1min};
    Log log;
    AlarmClock alarm{clock, std::make_unique<RecordingBell>(log), 7h};
    alarm.tick();
    alarm.stop();
    clock.advance(2h);
    alarm.tick();
    LLD_CHECK(log == (Log{"ring", "silence"}));
    clock.advance(days{1});  // Tuesday
    alarm.tick();
    LLD_CHECK(log.back() == "ring");
}

// Snooze at 07:00. At 07:08:59 it is still quiet; one second later, at
// 07:09:00, it rings. The two checks pin the 9-minute edge exactly.
LLD_TEST(snooze_rings_again_after_nine_minutes) {
    FakeClock clock{monday_0659 + 1min};
    Log log;
    AlarmClock alarm{clock, std::make_unique<RecordingBell>(log), 7h};
    alarm.tick();
    LLD_CHECK(alarm.snooze());
    clock.advance(8min + 59s);
    alarm.tick();
    LLD_CHECK(!alarm.ringing());
    clock.advance(1s);
    alarm.tick();
    LLD_CHECK(alarm.ringing());
}

// Three rounds of snooze, wait 9 minutes, ring again. Each snooze() is
// accepted. The fourth is refused (false), and the alarm keeps ringing.
LLD_TEST(three_snoozes_at_most) {
    FakeClock clock{monday_0659 + 1min};
    Log log;
    AlarmClock alarm{clock, std::make_unique<RecordingBell>(log), 7h};
    alarm.tick();
    for (int round = 0; round < AlarmClock::max_snoozes; ++round) {
        LLD_CHECK(alarm.snooze());
        clock.advance(AlarmClock::snooze_length);
        alarm.tick();
    }
    LLD_CHECK(!alarm.snooze());
    LLD_CHECK(alarm.ringing());
}

// Ring, snooze (the bell logs "silence"), then stop while snoozed. When
// the snooze would have ended, nothing rings. The log also proves stop did
// not call silence() a second time: the bell was not ringing.
LLD_TEST(stop_while_snoozed_ends_the_morning) {
    FakeClock clock{monday_0659 + 1min};
    Log log;
    AlarmClock alarm{clock, std::make_unique<RecordingBell>(log), 7h};
    alarm.tick();
    LLD_CHECK(alarm.snooze());
    alarm.stop();
    clock.advance(AlarmClock::snooze_length);
    alarm.tick();
    LLD_CHECK(log == (Log{"ring", "silence"}));  // no second ring; stop did not silence twice
}

// Stop pressed at 06:59, before the alarm: at 07:00 it stays quiet.
LLD_TEST(stop_before_the_wake_time_skips_today) {
    FakeClock clock{monday_0659};
    Log log;
    AlarmClock alarm{clock, std::make_unique<RecordingBell>(log), 7h};
    alarm.stop();
    clock.advance(1min);
    alarm.tick();
    LLD_CHECK(log.empty());
}

// The constructor's two checks: a null bell, and a wake time of 24h (one
// past the last allowed minute, 23:59), each throw std::invalid_argument.
LLD_TEST(refuses_a_missing_bell_or_a_bad_wake_time) {
    FakeClock clock{monday_0659};
    Log log;
    LLD_CHECK_THROWS(AlarmClock(clock, nullptr, 7h), std::invalid_argument);
    LLD_CHECK_THROWS(AlarmClock(clock, std::make_unique<RecordingBell>(log), 24h),
                     std::invalid_argument);
}
// [/snippet:tests]
