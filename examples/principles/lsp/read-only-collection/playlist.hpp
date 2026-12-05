#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "song.hpp"
#include "song_list.hpp"

// [snippet:playlist]
// A list the listener edits. It is a SongList, and adds editing. The
// editing functions are not virtual and not in SongList, so no other kind
// of list ever has to pretend to support them. `final`: nothing derives
// from Playlist.
class Playlist final : public SongList {
public:
    explicit Playlist(std::string name);  // throws if the name is empty

    // Postcondition: size() is one larger and at(size() - 1) is `song`.
    // Throws std::invalid_argument for a song check_song refuses, and then
    // the list is unchanged. `song` is taken by value (a copy the
    // playlist then keeps).
    void add(Song song);
    // Throws std::out_of_range if there is no entry at `index`.
    void remove_at(std::size_t index);

    // The three reading functions SongList asks for. `override` makes the
    // compiler check that each really replaces a SongList function.
    // songs_.at(index) throws std::out_of_range for index >= size(), which
    // is exactly what the contract promises.
    const std::string& name() const override { return name_; }
    std::size_t size() const override { return songs_.size(); }
    const Song& at(std::size_t index) const override { return songs_.at(index); }

private:
    std::string name_;         // never empty: the constructor checks it
    std::vector<Song> songs_;  // in playing order, owned by value
};

// Adds each song from `from` whose title is not already in `playlist`,
// and returns how many it added. The parameter types say who is edited:
// Playlist& (may change) for the destination, const SongList& (read only)
// for the source. Only the destination must be editable; any SongList can
// be the source, so a Chart can be passed as `from` but never as
// `playlist`. Throws std::invalid_argument (from add) if a source song is
// refused; songs added before that stay added.
std::size_t add_missing(Playlist& playlist, const SongList& from);
// [/snippet:playlist]
