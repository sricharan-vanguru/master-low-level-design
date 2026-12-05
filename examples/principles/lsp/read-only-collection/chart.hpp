#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "song.hpp"
#include "song_list.hpp"

// [snippet:chart]
// One line of the chart: a song and how many times it was played this
// week. `long long` is a wide integer type, so large counts fit.
struct ChartEntry {
    Song song;
    long long plays;
};

// This week's songs, most played first. A SongList with no editing at
// all: there is nothing to override and nothing to refuse.
class Chart final : public SongList {
public:
    // Sorts by plays, most first; equal plays keep their given order.
    // Throws std::invalid_argument for an empty name, a bad song, or
    // negative plays. Both arguments are taken by value and moved into
    // the members, so the chart owns its own copy of the entries. All
    // checking and sorting happen here, once: after construction there is
    // no function that can change a Chart.
    Chart(std::string name, std::vector<ChartEntry> entries);

    // SongList's three reading functions, kept in Chart's own way: at(i)
    // returns the song part of entry i. entries_.at(index) throws
    // std::out_of_range for a bad index, the same failure the contract
    // promises.
    const std::string& name() const override { return name_; }
    std::size_t size() const override { return entries_.size(); }
    const Song& at(std::size_t index) const override { return entries_.at(index).song; }
    // An extra, Chart-only reader. It is not part of SongList, so code
    // written against SongList neither sees nor needs it.
    long long plays_at(std::size_t index) const { return entries_.at(index).plays; }

private:
    std::string name_;
    std::vector<ChartEntry> entries_;  // different storage from Playlist
};
// [/snippet:chart]
