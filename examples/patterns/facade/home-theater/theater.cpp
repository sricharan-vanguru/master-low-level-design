#include "theater.hpp"

#include <stdexcept>
#include <string>

// [snippet:facade-impl]
// The constructor's member initialiser list (after the `:`) stores the
// address of each device (`&lights` is "the address of lights") and a copy
// of the settings. Then the body checks the settings.
HomeTheater::HomeTheater(Lights& lights, Screen& screen, Projector& projector,
                         Amplifier& amplifier, Player& player, Settings settings)
    : lights_{&lights},
      screen_{&screen},
      projector_{&projector},
      amplifier_{&amplifier},
      player_{&player},
      settings_{settings} {
    // Checked here, so that watch cannot fail half way through.
    // `valid` is a small local function (a lambda). The empty [] means it
    // uses nothing from around it: it only looks at its argument.
    // Throwing from a constructor means no HomeTheater is created at all,
    // so a facade with bad settings can never exist.
    const auto valid = [](int percent) { return percent >= 0 && percent <= 100; };
    if (!valid(settings.light_level) || !valid(settings.volume)) {
        throw std::out_of_range{"light level and volume must be from 0 to 100"};
    }
}

// "Check, then change". The only check the facade cannot do in advance is
// the title, so it does that first; after it, every step below is one the
// device accepts. `->` calls a member function through a pointer:
// player_->has(title) means "ask the player this facade points to".
void HomeTheater::watch(const std::string& title) {
    if (!player_->has(title)) {  // check first: nothing is half switched on
        throw std::invalid_argument{"no such title: " + title};
    }
    // Each device is switched on before its input or volume is set, because
    // the projector and amplifier throw std::logic_error otherwise. The
    // settings were checked in the constructor, so set_level and
    // set_volume cannot throw std::out_of_range here.
    lights_->set_level(settings_.light_level);
    screen_->lower();
    projector_->power_on();
    projector_->set_input(Source::player);
    amplifier_->power_on();
    amplifier_->set_input(Source::player);  // the step voice_watch forgot: sound from the player
    amplifier_->set_volume(settings_.volume);
    player_->power_on();
    player_->play(title);  // not refused now: the player is on and has the title
}

// The reverse of watch, roughly: the player first, so the film stops
// before its sound and picture go. Every call here is one the devices
// accept in any state, so finish never throws and can be called before
// any film, or twice. It always sets the lights to 100%, whatever they were.
void HomeTheater::finish() {
    player_->power_off();
    amplifier_->power_off();
    projector_->power_off();
    screen_->raise();
    lights_->set_level(100);
}
// [/snippet:facade-impl]
