#include <iostream>
#include <stdexcept>
#include <vector>

#include "before.hpp"
#include "chart.hpp"
#include "playlist.hpp"
#include "song.hpp"
#include "song_list.hpp"

using namespace std::chrono_literals;

namespace {
void show(const SongList& list) {
    std::cout << "  " << list.name() << ": " << list.size() << " songs, "
              << to_text(total_length(list)) << '\n';
    for (std::size_t i = 0; i < list.size(); ++i) {
        std::cout << "    " << i + 1 << ". " << list.at(i).title << ' '
                  << to_text(list.at(i).length) << '\n';
    }
}
}  // namespace

int main() {
    const std::vector<Song> mine{
        {"Long Road", 245s}, {"Night Drive", 210s}, {"Coastline", 312s}};
    const std::vector<Song> new_songs{{"Paper Moon", 224s}, {"Low Tide", 178s}};

    std::cout << "before:\n";
    before::Playlist road_trip_before{"Road trip"};
    for (const Song& song : mine) road_trip_before.add(song);
    before::Chart chart_before{"Top of the week", new_songs};
    // Both are Playlists, so both compile. Only one works.
    for (before::Playlist* playlist : {static_cast<before::Playlist*>(&road_trip_before),
                                       static_cast<before::Playlist*>(&chart_before)}) {
        try {
            const std::size_t added = before::add_missing(*playlist, {{"Blue Hour", 201s}});
            std::cout << "  added " << added << " to " << playlist->name() << '\n';
        } catch (const std::logic_error& error) {
            std::cout << "  " << playlist->name() << ": " << error.what() << '\n';
        }
    }

    std::cout << "after:\n";
    // [snippet:usage]
    // A playlist with the three songs in `mine`. add takes each song by
    // value, so the playlist keeps its own copies.
    Playlist road_trip{"Road trip"};
    for (const Song& song : mine) road_trip.add(song);

    // A chart built from three { song, plays } entries. Each innermost pair
    // of braces is a Song, e.g. {"Night Drive", 210s}; 210s means 210 seconds
    // (from std::chrono_literals). The constructor sorts by plays, so the
    // order becomes Paper Moon (1200), Night Drive (900), Low Tide (450).
    const Chart chart{"Top of the week", {{{"Night Drive", 210s}, 900},
                                          {{"Paper Moon", 224s}, 1200},
                                          {{"Low Tide", 178s}, 450}}};

    // The chart is a source, never a destination:
    // add_missing(chart, road_trip) does not compile.
    // Night Drive is already in the road trip, so only Paper Moon and
    // Low Tide are added: the call returns 2. show prints a whole list
    // through SongList only, so the same function serves both kinds.
    std::cout << "  added " << add_missing(road_trip, chart) << " from " << chart.name()
              << '\n';
    show(chart);
    show(road_trip);
    // [/snippet:usage]
}
