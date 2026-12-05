#include "before.hpp"

#include <iostream>

namespace before {

void Buzzer::ring() { std::cout << "BZZZ\n"; }
void Buzzer::silence() {}

// [snippet:before-impl]
// Called every second. Rings if it is a weekday, the wake time has
// passed, and the alarm has not already rung today. The rules are fine;
// the flaw is the first line, which asks the real system clock for the
// time. A test cannot choose "Monday 06:59" or "Saturday": it gets
// whatever time it happens to run at.
void AlarmClock::tick() {
    using namespace std::chrono;
    // floor<seconds> rounds the clock's reading down to a whole second.
    const auto now = floor<seconds>(system_clock::now());  // the real time, every call
    // Round down again, to the start of the day: today is "midnight today".
    const sys_days today = floor<days>(now);
    const weekday day{today};  // Monday, Tuesday, ... worked out from the date
    // Do nothing if already ringing, if it already rang today (an empty
    // rang_on_ never equals a date), or if it is the weekend.
    if (ringing_ || rang_on_ == today || day == Saturday || day == Sunday) return;
    // now - today is the time since midnight, so this reads "is it at
    // least wake_at o'clock?".
    if (now - today >= wake_at_) {
        rang_on_ = today;  // remember the day, so it rings only once
        ringing_ = true;
        buzzer_.ring();  // the buzzer it built itself: a test cannot see this
    }
}
// [/snippet:before-impl]

void AlarmClock::stop() {
    ringing_ = false;
    buzzer_.silence();
}

}  // namespace before
