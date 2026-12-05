#include "alarm_clock.hpp"

#include <stdexcept>
#include <utility>

using namespace std::chrono;

// [snippet:alarm-clock-impl]
// The constructor stores what it was given, then checks it. Throwing here
// means an AlarmClock either exists with a bell and a sensible wake time,
// or does not exist at all; no other function needs to check again.
AlarmClock::AlarmClock(const Clock& clock, std::unique_ptr<Bell> bell, minutes wake_at)
    // std::move hands the bell's ownership from the parameter to bell_.
    : clock_{clock}, bell_{std::move(bell)}, wake_at_{wake_at} {
    if (!bell_) throw std::invalid_argument("alarm clock needs a bell");  // null pointer
    // The wake time is a time of day: from 00:00 up to, but not including, 24:00.
    if (wake_at < minutes{0} || wake_at >= days{1}) {
        throw std::invalid_argument("wake time must be within one day");
    }
}

// Called every second. Decides whether to start ringing, from two
// sources: a snooze that has run out, or the daily wake time. The same
// rules as the "before" version, but the time comes from the injected
// clock_, so a test decides what time it is.
void AlarmClock::tick() {
    if (ringing_) return;  // already ringing: nothing to decide
    const sys_seconds now = clock_.now();  // the injected clock: real or fake
    // While snoozed, only one question matters: is the snooze over yet?
    // `if (snoozed_until_)` is true when the optional holds a time, and
    // *snoozed_until_ is that time.
    if (snoozed_until_) {
        if (now >= *snoozed_until_) {
            snoozed_until_.reset();  // empty it: no longer snoozing
            start_ringing();
        }
        return;  // either way, the daily check below does not run while snoozed
    }
    const sys_days today = floor<days>(now);  // round down to midnight today
    const weekday day{today};
    // Already rang (or was stopped) today, or the weekend: stay quiet.
    if (rang_on_ == today || day == Saturday || day == Sunday) return;
    // now - today is the time since midnight: has the wake time arrived?
    if (now - today >= wake_at_) {
        rang_on_ = today;  // so it does not ring again today
        snoozes_ = 0;      // a new morning: all 3 snoozes are available again
        start_ringing();
    }
}

// Silences the bell for snooze_length and returns true, or refuses and
// returns false (changing nothing) if it is not ringing or this morning's
// snoozes are used up. tick() starts it ringing again when the time comes.
bool AlarmClock::snooze() {
    if (!ringing_ || snoozes_ == max_snoozes) return false;
    ++snoozes_;
    ringing_ = false;
    snoozed_until_ = clock_.now() + snooze_length;  // 9 minutes from now
    bell_->silence();  // -> calls through the pointer; bell_ is never null
    return true;
}

// Ends this morning's alarm, whether it is ringing, snoozed, or not
// started yet. Setting rang_on_ to today makes tick() treat today as
// done, which is also how pressing stop before 7:00 skips today.
void AlarmClock::stop() {
    rang_on_ = floor<days>(clock_.now());  // quiet until tomorrow, even if pressed early
    snoozed_until_.reset();  // cancel a snooze, so it cannot ring again
    if (ringing_) bell_->silence();  // only silence a bell that is ringing
    ringing_ = false;
}

void AlarmClock::start_ringing() {
    ringing_ = true;
    bell_->ring();
}
// [/snippet:alarm-clock-impl]
