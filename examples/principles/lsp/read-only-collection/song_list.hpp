#pragma once

#include <chrono>
#include <cstddef>
#include <string>
#include <string_view>

#include "song.hpp"

// [snippet:song-list]
// Read-only access to an ordered list of songs. This is the whole
// contract every implementation must keep:
//   - name() is never empty;
//   - at(i) returns the song at position i for every i < size(), and
//     throws std::out_of_range for i >= size();
//   - reading never changes the list.
// It is an interface: `= 0` makes each function "pure virtual", so
// SongList has no code of its own for them and cannot be created on its
// own. Every class derived from it must supply all three, and every one is
// `const`, so the interface offers no way to edit a list at all.
class SongList {
public:
    // Virtual, so destroying a derived list through a SongList pointer
    // runs the derived class's destructor too.
    virtual ~SongList() = default;
    virtual const std::string& name() const = 0;
    virtual std::size_t size() const = 0;
    virtual const Song& at(std::size_t index) const = 0;

protected:
    // Protected: only derived classes may construct or copy the SongList
    // part. Outside code cannot copy a Playlist or Chart into a bare
    // SongList and lose the derived part ("slicing").
    SongList() = default;
    SongList(const SongList&) = default;
    SongList& operator=(const SongList&) = default;
};

// Written once, against the contract; works for every SongList. Both use
// only size() and at(i): a loop from i = 0 while i < size(), so at(i) is
// never asked for a position that is not there.
// total_length: the sum of every song's length (0 seconds for an empty
// list).
std::chrono::seconds total_length(const SongList& list);
// contains: true if some song's title equals `title` exactly (case
// matters). It stops at the first match. std::string_view lets a caller
// pass a std::string or a "literal" without making a copy.
bool contains(const SongList& list, std::string_view title);
// [/snippet:song-list]
