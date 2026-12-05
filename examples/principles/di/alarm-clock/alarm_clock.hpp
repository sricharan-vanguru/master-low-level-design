#pragma once

#include <chrono>
#include <memory>
#include <optional>

// [snippet:ports]
// The two things the alarm rules need from the outside world, described
// from the alarm clock's point of view. They live with the alarm clock,
// not with the hardware code.

// "Something that can tell the time." An interface: it has no data and no
// code of its own, only a promise that every kind of clock (the real one,
// or a fake one in a test) can answer now().
class Clock {
public:
    // virtual destructor: destroying a real clock through a Clock pointer
    // or reference runs the real clock's destructor too.
    virtual ~Clock() = default;
    // `= 0` makes now() pure virtual: Clock itself has no body for it, and
    // every concrete clock must write one. sys_seconds is a point in time,
    // counted in whole seconds (UTC, as the page's limits section says).
    [[nodiscard]] virtual std::chrono::sys_seconds now() const = 0;

protected:
    // Protected, not public: only derived classes can use these. That
    // stops code outside the family from copying through Clock references
    // (`a = b` for two Clock&), which would copy only the Clock part and
    // slice off the rest of the real clock. See the idiom reference,
    // "Interfaces: virtual, override, and final".
    Clock() = default;
    Clock(const Clock&) = default;
    Clock& operator=(const Clock&) = default;
};

// "Something that can make a noise and stop." The real one drives a
// speaker; a test one just writes down what it was asked to do.
class Bell {
public:
    virtual ~Bell() = default;
    virtual void ring() = 0;
    virtual void silence() = 0;

protected:
    // The same protection against slicing as Clock.
    Bell() = default;
    Bell(const Bell&) = default;
    Bell& operator=(const Bell&) = default;
};
// [/snippet:ports]

// [snippet:alarm-clock]
// Rings once a day at wake_at, Monday to Friday. Snooze silences it for
// 9 minutes, at most 3 times; stop silences it until the next day (and,
// if pressed before the wake time, skips today's alarm).
// It never reads the real time or builds its own bell: both come in
// through the constructor (constructor injection), so a test can hand it
// a fake clock and a bell that records what happened.
class AlarmClock {
public:
    // One value each, shared by every AlarmClock (static) and fixed when
    // compiling (constexpr). Tests use them too, instead of repeating 9 and 3.
    static constexpr std::chrono::minutes snooze_length{9};
    static constexpr int max_snoozes = 3;

    // Throws std::invalid_argument if bell is null or wake_at is not
    // within one day. The clock must outlive this object.
    // The clock is borrowed (a reference: main keeps it). The bell is
    // handed over: std::unique_ptr<Bell> means "you own this now", so the
    // caller passes std::make_unique<...>(...) or std::move(a_pointer).
    AlarmClock(const Clock& clock, std::unique_ptr<Bell> bell, std::chrono::minutes wake_at);
    // A temporary clock would be destroyed at the end of the statement,
    // leaving clock_ dangling, so passing one does not compile.
    // How: a temporary (such as SystemClock{}) prefers a `&&` parameter,
    // so the compiler picks this overload, and `= delete` makes using it
    // an error. A named clock still picks the `const Clock&` one above.
    AlarmClock(const Clock&& clock, std::unique_ptr<Bell> bell, std::chrono::minutes wake_at) = delete;

    // A moved-from alarm clock would have no bell, so moving is not offered.
    // (Copying is not offered either: a unique_ptr member cannot be copied.)
    AlarmClock(AlarmClock&&) = delete;
    AlarmClock& operator=(AlarmClock&&) = delete;

    void tick();  // called often (every second) by the main loop
    bool snooze();  // false if not ringing or out of snoozes; then nothing changes
    void stop();
    [[nodiscard]] bool ringing() const { return ringing_; }

private:
    void start_ringing();

    const Clock& clock_;          // not owned; shared with the rest of the program
    std::unique_ptr<Bell> bell_;  // owned; never null
    std::chrono::minutes wake_at_;
    // The date of the last alarm (or of a stop), or empty if neither has
    // happened yet. Used to ring at most once a day.
    std::optional<std::chrono::sys_days> rang_on_;
    // When a snooze ends, or empty when not snoozing.
    std::optional<std::chrono::sys_seconds> snoozed_until_;
    int snoozes_ = 0;  // snoozes used this morning; reset when the alarm first rings
    bool ringing_ = false;
};
// [/snippet:alarm-clock]
