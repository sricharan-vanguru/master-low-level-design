#include "playlist.hpp"

#include <stdexcept>
#include <utility>

Playlist::Playlist(std::string name) : name_{std::move(name)} {
    if (name_.empty()) throw std::invalid_argument{"a playlist needs a name"};
}

void Playlist::add(Song song) {
    check_song(song);
    songs_.push_back(std::move(song));
}

void Playlist::remove_at(std::size_t index) {
    if (index >= songs_.size()) throw std::out_of_range{"no song at that position"};
    songs_.erase(songs_.begin() + static_cast<std::ptrdiff_t>(index));
}

// [snippet:add-missing]
// One pass over the source. For each song, ask the destination "do you
// already have this title?" and add it only if the answer is no.
std::size_t add_missing(Playlist& playlist, const SongList& from) {
    std::size_t added = 0;  // how many songs this call has added
    // from.size() is read again on every step. That matters when a list
    // is its own source: nothing is added then (every title is already
    // there), so the size does not change and the loop still ends.
    for (std::size_t i = 0; i < from.size(); ++i) {
        // contains() reads the destination as a SongList; titles added
        // earlier in this same loop count too, so a title that appears twice
        // in `from` is added only once.
        if (!contains(playlist, from.at(i).title)) {
            playlist.add(from.at(i));  // add takes a copy, made before it runs
            ++added;
        }
    }
    return added;
}
// [/snippet:add-missing]
