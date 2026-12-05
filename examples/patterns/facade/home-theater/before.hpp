#pragma once

#include <string>

#include "devices.hpp"

// Before: every client drives the devices itself.
namespace before {

// The remote-control app's "watch" button.
void remote_watch(const std::string& title, Lights& lights, Screen& screen,
                  Projector& projector, Amplifier& amplifier, Player& player);

// The voice assistant's "play ... in the cinema room".
void voice_watch(const std::string& title, Lights& lights, Screen& screen,
                 Projector& projector, Amplifier& amplifier, Player& player);

}  // namespace before
