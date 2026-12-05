#pragma once

#include <set>
#include <string>
#include <utility>

// The subsystem: five devices, each with its own rules. Each one is
// usable on its own, and each throws std::logic_error when it is used
// in the wrong order, the way real devices ignore or reject commands.

enum class Source { tv, player };

// [snippet:devices]
// The room's dimmable lights. The only state is a brightness from 0 (off)
// to 100 (full), and a new Lights object starts at full brightness.
// `final` means no class can inherit from this one: each device is a
// plain, concrete class, and nothing here needs to replace it.
class Lights final {
public:
    void set_level(int percent);  // 0 to 100; throws std::out_of_range otherwise
    int level() const { return level_; }

private:
    int level_ = 100;
};

// The projection screen: rolled up (the starting state) or lowered. It
// has no rules at all; lowering a screen that is already down is fine.
class Screen final {
public:
    void lower() { down_ = true; }
    void raise() { down_ = false; }
    bool is_down() const { return down_; }

private:
    bool down_ = false;
};

// The projector: off or on, and showing one input (the tv or the
// player). Its rule is about order: the input can only be chosen while it
// is on, so set_input on a projector that is off throws std::logic_error.
// Switching it off also puts the input back to tv, its starting value.
class Projector final {
public:
    void power_on() { on_ = true; }   // switching on twice is harmless
    void power_off();                 // also returns the input to tv
    void set_input(Source source);    // only while on; throws std::logic_error when off
    bool is_on() const { return on_; }
    Source input() const { return input_; }

private:
    bool on_ = false;
    Source input_ = Source::tv;
};

// The amplifier, which makes the sound. Like the projector, it must be on
// before its input or volume is set (std::logic_error otherwise), and the
// volume must be 0 to 100 (std::out_of_range otherwise). Its input starts
// as tv, and power_off leaves the input and volume as they were. Nothing
// here knows that the input must be the player for a film to have sound:
// that rule involves two devices, so no single device can enforce it.
class Amplifier final {
public:
    void power_on() { on_ = true; }
    void power_off() { on_ = false; }
    void set_input(Source source);    // only while on; throws std::logic_error when off
    void set_volume(int volume);      // only while on; 0 to 100
    bool is_on() const { return on_; }
    Source input() const { return input_; }
    int volume() const { return volume_; }

private:
    bool on_ = false;
    Source input_ = Source::tv;
    int volume_ = 20;
};

// The film player. It is given its library of titles when it is made,
// and can play only one of those, and only while it is on. playing()
// returns the title now playing, or an empty string when nothing is.
class Player final {
public:
    // The library is taken by value and then moved into the member. A
    // named set from the caller is copied into the parameter; a brace list
    // of titles, as in main, builds the parameter directly. std::move then
    // hands the parameter's contents to library_ without a second copy.
    // `explicit` stops a bare std::set from silently turning into a Player.
    explicit Player(std::set<std::string> library) : library_{std::move(library)} {}
    void power_on() { on_ = true; }
    void power_off();                         // also stops playing
    // A std::set holds each title at most once, so count is 1 when the
    // title is in the library and 0 when it is not.
    bool has(const std::string& title) const { return library_.count(title) != 0; }
    // Only while on (std::logic_error otherwise), and only a title it has
    // (std::invalid_argument otherwise). Playing while a film is already
    // playing simply switches to the new title.
    void play(const std::string& title);
    void stop() { playing_.clear(); }
    bool is_on() const { return on_; }
    const std::string& playing() const { return playing_; }  // empty when stopped

private:
    std::set<std::string> library_;
    bool on_ = false;
    std::string playing_;
};
// [/snippet:devices]

// One line describing every device, for the example's output.
std::string status(const Lights& lights, const Screen& screen, const Projector& projector,
                   const Amplifier& amplifier, const Player& player);
