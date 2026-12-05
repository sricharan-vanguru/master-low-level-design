#include "before.hpp"

#include <string>

namespace before {

// [snippet:before-impl]
// The remote-control app's "watch" button, written first and carefully.
// Every client takes all five devices by reference (`&`): it changes the
// caller's real devices, not copies. The nine steps run in an order every
// device accepts: each device is switched on before its input or volume
// is set. Its one weakness is the title: play(title) is the last step, so
// an unknown title throws std::invalid_argument after the other eight
// steps have already changed the room.
void remote_watch(const std::string& title, Lights& lights, Screen& screen,
                  Projector& projector, Amplifier& amplifier, Player& player) {
    lights.set_level(10);
    screen.lower();
    projector.power_on();
    projector.set_input(Source::player);
    amplifier.power_on();
    amplifier.set_input(Source::player);
    amplifier.set_volume(35);
    player.power_on();
    player.play(title);
}

// Written later, by someone else, from memory. It goes wrong in two
// places, marked below. Neither shows up as a compile error, and the
// second one does not even throw: the code runs and the room is wrong.
void voice_watch(const std::string& title, Lights& lights, Screen& screen,
                 Projector& projector, Amplifier& amplifier, Player& player) {
    player.power_on();
    // Bug 1: the player is started before anything else, and the title is
    // only checked here. An unknown title throws, and the exception leaves
    // the function with the player already switched on.
    player.play(title);  // an unknown title throws here, with the player already on
    lights.set_level(10);
    screen.lower();
    projector.power_on();
    projector.set_input(Source::player);
    amplifier.power_on();
    // Bug 2: amplifier.set_input(Source::player) is missing. The amplifier
    // starts on its tv input and nothing changes it, so the film plays on
    // the projector while the amplifier listens to the tv.
    amplifier.set_volume(35);  // the input is still tv: picture, but no sound
}
// [/snippet:before-impl]

}  // namespace before
