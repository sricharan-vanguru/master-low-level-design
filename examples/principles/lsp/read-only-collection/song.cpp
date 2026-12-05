#include "song.hpp"

#include <stdexcept>

void check_song(const Song& song) {
    if (song.title.empty()) {
        throw std::invalid_argument{"a song needs a title"};
    }
    if (song.length <= std::chrono::seconds{0}) {
        throw std::invalid_argument{"a song must have a positive length: " + song.title};
    }
}

std::string to_text(std::chrono::seconds length) {
    const auto minutes = length.count() / 60;
    const auto seconds = length.count() % 60;
    return std::to_string(minutes) + (seconds < 10 ? ":0" : ":") + std::to_string(seconds);
}
