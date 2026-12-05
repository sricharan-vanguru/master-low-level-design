#include "devices.hpp"

#include <stdexcept>
#include <string>

namespace {
const char* name(Source source) {
    switch (source) {
    case Source::tv:
        return "tv";
    case Source::player:
        return "player";
    }
    throw std::invalid_argument{"unknown source"};
}

void require_on(bool on, const char* device) {
    if (!on) {
        throw std::logic_error{std::string{device} + " is off"};
    }
}

void require_percent(int value, const char* what) {
    if (value < 0 || value > 100) {
        throw std::out_of_range{std::string{what} + " must be from 0 to 100"};
    }
}
}  // namespace

void Lights::set_level(int percent) {
    require_percent(percent, "light level");
    level_ = percent;
}

void Projector::power_off() {
    on_ = false;
    input_ = Source::tv;
}

void Projector::set_input(Source source) {
    require_on(on_, "projector");
    input_ = source;
}

void Amplifier::set_input(Source source) {
    require_on(on_, "amplifier");
    input_ = source;
}

void Amplifier::set_volume(int volume) {
    require_on(on_, "amplifier");
    require_percent(volume, "volume");
    volume_ = volume;
}

void Player::power_off() {
    on_ = false;
    playing_.clear();
}

void Player::play(const std::string& title) {
    require_on(on_, "player");
    if (!has(title)) {
        throw std::invalid_argument{"no such title: " + title};
    }
    playing_ = title;
}

std::string status(const Lights& lights, const Screen& screen, const Projector& projector,
                   const Amplifier& amplifier, const Player& player) {
    std::string out = "lights " + std::to_string(lights.level()) + "%";
    out += screen.is_down() ? ", screen down" : ", screen up";
    out += projector.is_on() ? std::string{", projector on "} + name(projector.input())
                             : std::string{", projector off"};
    out += amplifier.is_on() ? std::string{", amplifier on "} + name(amplifier.input()) +
                                   " volume " + std::to_string(amplifier.volume())
                             : std::string{", amplifier off"};
    out += player.playing().empty() ? (player.is_on() ? ", player on" : ", player off")
                                    : ", playing " + player.playing();
    return out;
}
