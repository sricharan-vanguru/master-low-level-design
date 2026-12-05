#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "song.hpp"

namespace before {

// [snippet:before]
// The "before" design. Playlist itself is fine: a list of songs the
// listener can edit. The flaw is Chart, below. Playlist's editing
// functions are `virtual`, so a derived class may replace them, and code
// written against Playlist& calls whichever version the real object has.
class Playlist {
public:
    // `explicit` stops a plain std::string being silently turned into a
    // Playlist. Throws std::invalid_argument if the name is empty.
    explicit Playlist(std::string name);  // throws if the name is empty
    // A virtual destructor, so deleting a derived object through a
    // Playlist pointer runs the derived class's clean-up too.
    virtual ~Playlist() = default;

    // These comments are the contract: what every caller may rely on.
    // Postcondition: size() is one larger and at(size() - 1) is `song`.
    // Throws std::invalid_argument for a song check_song refuses.
    virtual void add(Song song);
    // Throws std::out_of_range if there is no entry at `index`.
    virtual void remove_at(std::size_t index);

    const std::string& name() const { return name_; }
    std::size_t size() const { return songs_.size(); }
    // std::vector::at checks the index and throws std::out_of_range when
    // it is too big, so a bad index can never read past the end.
    const Song& at(std::size_t index) const { return songs_.at(index); }

protected:
    // Copying is allowed only from inside the hierarchy (protected), which
    // stops "slicing": copying a Chart into a plain Playlist by accident.
    Playlist(const Playlist&) = default;
    Playlist& operator=(const Playlist&) = default;

private:
    std::string name_;
    std::vector<Song> songs_;  // the songs, in playing order, owned by value
};

// This week's most-played songs. Listeners must not edit it, so the
// editing functions are overridden to refuse. THE FLAW: Chart says it is a
// Playlist (public inheritance), yet it breaks every editing promise
// above. Code that accepts a Playlist& compiles with a Chart and then
// fails at run time. `final` means nothing may derive from Chart.
class Chart final : public Playlist {
public:
    Chart(std::string name, const std::vector<Song>& songs);
    void add(Song song) override;                // always throws std::logic_error
    void remove_at(std::size_t index) override;  // always throws std::logic_error
};

// Written against Playlist: adds each song whose title is not already in
// the playlist, and returns how many it added. Correct for a real
// Playlist; given a Chart, the first song it tries to add throws
// std::logic_error, an exception add's contract never mentions.
std::size_t add_missing(Playlist& playlist, const std::vector<Song>& songs);
// [/snippet:before]

}  // namespace before
