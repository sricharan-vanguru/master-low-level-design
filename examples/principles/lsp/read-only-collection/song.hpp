#pragma once

#include <chrono>
#include <string>

// [snippet:song]
struct Song {
    std::string title;
    std::chrono::seconds length;
};

// Throws std::invalid_argument for an empty title or a length that is
// not positive.
void check_song(const Song& song);

// "m:ss", for example "4:05".
std::string to_text(std::chrono::seconds length);
// [/snippet:song]
