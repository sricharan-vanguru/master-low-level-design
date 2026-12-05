#pragma once

#include <chrono>
#include <optional>

// [snippet:before]
// Before: the alarm clock builds its own buzzer and reads the real time
// itself. The rule "ring at 7:00 on weekdays" can only be checked by
// waiting for 7:00 on a weekday.
namespace before {

// The speaker. AlarmClock creates one of these itself (see buzzer_ below),
// so nothing outside the class can swap it or see whether it rang.
class Buzzer {
public:
    void ring();     // drives the speaker (here: prints to std::cout)
    void silence();
};

// The alarm rules: ring once a day at wake_at, Monday to Friday. The
// problem is not the rules but where its two inputs come from: the time
// is read from the real system clock inside tick(), and the buzzer is a
// member it builds for itself. Both are hidden inside the class.
class AlarmClock {
public:
    // wake_at is the time of day to ring, as minutes after midnight:
    // 7 hours is std::chrono::minutes{420}. explicit stops a minutes value
    // from turning into an AlarmClock by accident.
    explicit AlarmClock(std::chrono::minutes wake_at) : wake_at_{wake_at} {}
    void tick();  // called every second by the main loop
    void stop();

private:
    std::chrono::minutes wake_at_;
    Buzzer buzzer_;  // created here; cannot be replaced
    // The day the alarm last rang, or empty (std::nullopt) if it has not
    // rung yet. sys_days is a date: a count of whole days since 1970-01-01.
    std::optional<std::chrono::sys_days> rang_on_;
    bool ringing_ = false;
};

}  // namespace before
// [/snippet:before]
