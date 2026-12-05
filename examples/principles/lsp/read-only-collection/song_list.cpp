#include "song_list.hpp"

std::chrono::seconds total_length(const SongList& list) {
    std::chrono::seconds total{0};
    for (std::size_t i = 0; i < list.size(); ++i) {
        total += list.at(i).length;
    }
    return total;
}

bool contains(const SongList& list, std::string_view title) {
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (list.at(i).title == title) return true;
    }
    return false;
}
