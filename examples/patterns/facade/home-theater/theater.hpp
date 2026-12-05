#pragma once

#include <string>

#include "devices.hpp"

// [snippet:facade]
// The facade: the two things people usually want from the whole set of
// devices, in the right order. It borrows the devices, which stay usable
// directly for anything it does not cover.
//
// It owns nothing: it keeps one pointer to each device, and its job is to
// know the procedure (which device, in which order, with which value).
class HomeTheater final {
public:
    // The two values a film needs, given once when the facade is made.
    // The `= 10` and `= 35` are default member values, so an empty `{}`
    // passed to the constructor means "light level 10, volume 35".
    struct Settings {
        int light_level = 10;
        int volume = 35;
    };

    // The devices must outlive this object. Throws std::out_of_range
    // unless both settings are from 0 to 100. The devices are taken as
    // references, so a caller cannot pass a null device; the constructor
    // stores their addresses in the pointer members below.
    HomeTheater(Lights& lights, Screen& screen, Projector& projector, Amplifier& amplifier,
                Player& player, Settings settings);

    // Throws std::invalid_argument, before changing anything, if the
    // player does not have the title.
    // Otherwise sets up all five devices in an order they accept and starts
    // the film. Calling it again while a film plays switches to the new title.
    void watch(const std::string& title);
    // Returns every device to rest: player, amplifier and projector off,
    // screen up, lights at 100%. Never throws, and is safe to call twice.
    void finish();

private:
    // Borrowed, not owned: pointers to devices that live elsewhere (in the
    // example, in main). The facade never deletes them. Pointers rather
    // than reference members keep the class copy-assignable.
    Lights* lights_;
    Screen* screen_;
    Projector* projector_;
    Amplifier* amplifier_;
    Player* player_;
    Settings settings_;
};
// [/snippet:facade]
