#include "before.hpp"

#include <stdexcept>
#include <utility>

namespace before {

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

// [snippet:before-impl]
// FLAWED. The constructor first builds the Playlist part with the name
// (`: Playlist{std::move(name)}`; std::move hands the string over instead
// of copying it). Then it fills itself with the songs.
Chart::Chart(std::string name, const std::vector<Song>& songs) : Playlist{std::move(name)} {
    for (const Song& song : songs) {
        // `Playlist::add` names the base class's version directly, so the
        // call skips Chart's own add, which would throw. Warning sign: the
        // class cannot use its own public interface to build itself.
        Playlist::add(song);  // goes around its own override to fill itself
    }
}

// Where it goes wrong: these overrides replace "add the song" and "remove
// the song" with "always fail". The parameters have no names because they
// are never used. Any caller holding a Playlist& that is really a Chart
// gets std::logic_error, which Playlist's contract never promised.
void Chart::add(Song) { throw std::logic_error{"a chart cannot be edited"}; }
void Chart::remove_at(std::size_t) { throw std::logic_error{"a chart cannot be edited"}; }
// [/snippet:before-impl]

std::size_t add_missing(Playlist& playlist, const std::vector<Song>& songs) {
    std::size_t added = 0;
    for (const Song& song : songs) {
        bool found = false;
        for (std::size_t i = 0; i < playlist.size(); ++i) {
            if (playlist.at(i).title == song.title) found = true;
        }
        if (!found) {
            playlist.add(song);
            ++added;
        }
    }
    return added;
}

}  // namespace before
