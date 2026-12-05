// A simulated morning: the real alarm rules, a fake clock, and a bell that
// prints. (before::AlarmClock is compiled but not run: what it prints
// depends on the real day and time.)
#include <iomanip>
#include <iostream>
#include <memory>

#include "alarm_clock.hpp"
#include "devices.hpp"
#include "fakes.hpp"

namespace {

void show(const char* what, const Clock& clock) {
    using namespace std::chrono;
    const sys_seconds now = clock.now();
    const sys_days today = floor<days>(now);
    const hh_mm_ss time{now - today};
    static const char* const names[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    std::cout << names[weekday{today}.c_encoding()] << ' ' << std::setfill('0') << std::setw(2)
              << time.hours().count() << ':' << std::setw(2) << time.minutes().count() << "  "
              << what << '\n';
}

}  // namespace

int main() {
    using namespace std::chrono;
    using namespace std::chrono_literals;

    // [snippet:wiring]
    // The composition root: main creates the parts and decides who owns what.
    // 2026y / November / 16 is a date (a Monday) written with chrono's `/`
    // syntax; sys_days{...} turns it into midnight of that day, and adding
    // 6h + 59min gives 06:59. (2026y, 6h, 59min come from chrono_literals.)
    const sys_seconds monday_0659 = sys_days{2026y / November / 16} + 6h + 59min;
    // Declared before alarm, so it is destroyed after alarm: the reference
    // the alarm clock keeps to it stays valid for the alarm's whole life.
    FakeClock clock{monday_0659};  // in the real device: SystemClock clock;
    // make_unique creates a TerminalBell (printing to std::cout) and the
    // unique_ptr is handed straight to the alarm clock, which then owns
    // it. 7h is the wake time, 07:00; it converts to minutes{420}.
    AlarmClock alarm{clock, std::make_unique<TerminalBell>(std::cout), 7h};
    // [/snippet:wiring]

    // [snippet:usage]
    // show(what, clock) prints the fake clock's day and time, then `what`.
    // Nothing waits: advance() moves the fake clock, then tick() is called
    // by hand, as the main loop of a real device would every second.
    show("tick", clock);
    alarm.tick();  // 06:59: before the wake time, nothing happens
    clock.advance(1min);
    show("tick", clock);
    alarm.tick();  // 07:00 on a Monday: the bell rings
    show("snooze", clock);
    alarm.snooze();  // quiet until 07:09 (it returns true; not needed here)
    clock.advance(9min);
    show("tick", clock);
    alarm.tick();  // 07:09: the snooze is over, so it rings again
    show("stop", clock);
    alarm.stop();  // quiet, and today counts as done
    clock.advance(30min);
    show("tick (already rang today)", clock);
    alarm.tick();  // 07:39 Monday: already rang today, stays quiet
    clock.advance(days{5});
    show("tick (weekend)", clock);
    alarm.tick();  // 07:39 Saturday: a weekend, stays quiet
    // [/snippet:usage]
}
