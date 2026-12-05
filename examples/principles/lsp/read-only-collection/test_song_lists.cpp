#include <chrono>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "before.hpp"
#include "chart.hpp"
#include "lld_test.hpp"
#include "playlist.hpp"
#include "song_list.hpp"

using namespace std::chrono_literals;

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from
// the site's small test header, lld_test.hpp.

// The flaw, pinned: code written for Playlist fails on a Chart. The test
// holds the old Chart through a Playlist& (allowed, because a
// before::Chart is a Playlist) and proves add_missing then throws
// std::logic_error. Low Tide is not in the chart, so add_missing does try
// to add it.
LLD_TEST(before_a_chart_breaks_code_written_for_playlists) {
    before::Chart chart{"Top", {{"Paper Moon", 224s}}};
    before::Playlist& playlist = chart;
    LLD_CHECK_THROWS(before::add_missing(playlist, {{"Low Tide", 178s}}), std::logic_error);
}

// One contract test, run against every implementation of SongList.
// It takes the list as a const SongList&, so it can use only the contract,
// and `titles` is what the list should hold, in order. Each check is one
// promise from SongList's comment. (namespace { } keeps the helper private
// to this file.)
namespace {
void check_song_list_contract(const SongList& list, const std::vector<std::string>& titles) {
    LLD_CHECK(!list.name().empty());           // name() is never empty
    LLD_CHECK(list.size() == titles.size());  // the right number of songs
    // The songs, in order. The loop stops at the shorter of the two, so a
    // wrong size (already reported above) cannot make it read past an end.
    for (std::size_t i = 0; i < titles.size() && i < list.size(); ++i) {
        LLD_CHECK(list.at(i).title == titles[i]);
    }
    // total_length, the shared free function, agrees with adding up the
    // lengths by hand.
    std::chrono::seconds sum{0};
    for (std::size_t i = 0; i < list.size(); ++i) sum += list.at(i).length;
    LLD_CHECK(sum == total_length(list));
    // One past the last position is out of range, and must throw.
    LLD_CHECK_THROWS(list.at(list.size()), std::out_of_range);
}
}  // namespace

// The same checks on three lists: an empty playlist, a playlist with one
// song, and a chart. The chart is given plays 3 and 7, so after sorting
// Low Tide (7) comes before Paper Moon (3).

LLD_TEST(every_song_list_keeps_the_contract) {
    Playlist playlist{"Mine"};
    check_song_list_contract(playlist, {});  // empty
    playlist.add({"Long Road", 245s});
    check_song_list_contract(playlist, {"Long Road"});
    check_song_list_contract(Chart{"Top", {{{"Paper Moon", 224s}, 3}, {{"Low Tide", 178s}, 7}}},
                             {"Low Tide", "Paper Moon"});
}

// The fix, pinned at compile time: a chart cannot be a destination.
// static_assert stops the build if its condition is false, so these are
// tests that run in the compiler. std::is_invocable_v<F, Args...> is true
// when a function of type F can be called with those argument types;
// decltype(&add_missing) is the type of a pointer to add_missing.
//   1. add_missing(Playlist&, const Chart&) compiles: chart as a source;
//   2. add_missing(Chart&, const Playlist&) does not: chart as destination;
//   3. a Chart* cannot convert to a Playlist*: a Chart is not a Playlist.
static_assert(std::is_invocable_v<decltype(&add_missing), Playlist&, const Chart&>);
static_assert(!std::is_invocable_v<decltype(&add_missing), Chart&, const Playlist&>);
static_assert(!std::is_convertible_v<Chart*, Playlist*>);

// add's promise: one more song, and the new song is last.
LLD_TEST(add_keeps_its_postcondition) {
    Playlist playlist{"Mine"};
    playlist.add({"Long Road", 245s});
    playlist.add({"Coastline", 312s});
    LLD_CHECK(playlist.size() == 2);
    LLD_CHECK(playlist.at(1).title == "Coastline");
}

// The playlist already has Night Drive, so from the chart only Paper Moon
// is added, and it goes at the end (position 1).
LLD_TEST(add_missing_skips_titles_already_there) {
    Playlist playlist{"Mine"};
    playlist.add({"Night Drive", 210s});
    const Chart chart{"Top", {{{"Night Drive", 210s}, 900}, {{"Paper Moon", 224s}, 1200}}};
    LLD_CHECK(add_missing(playlist, chart) == 1);
    LLD_CHECK(playlist.at(1).title == "Paper Moon");
    LLD_CHECK(add_missing(playlist, playlist) == 0);  // as its own source, a list adds nothing
}

// Given A (5 plays), B (9), C (5): B comes first, and A and C, tied on 5,
// keep the order they were given in. That is what a stable sort promises.
LLD_TEST(chart_orders_by_plays_and_keeps_ties_in_order) {
    const Chart chart{"Top", {{{"A side", 100s}, 5}, {{"B side", 100s}, 9}, {{"C side", 100s}, 5}}};
    LLD_CHECK(chart.at(0).title == "B side");
    LLD_CHECK(chart.at(1).title == "A side");
    LLD_CHECK(chart.at(2).title == "C side");
    LLD_CHECK(chart.plays_at(0) == 9);
}

// Every refusal throws the documented exception, and a refused add
// leaves the playlist empty. The extra brackets around Chart{...} keep
// the macro from reading the commas inside the braces as separate macro
// arguments.
LLD_TEST(bad_input_is_refused) {
    Playlist playlist{"Mine"};
    LLD_CHECK_THROWS(playlist.add({"", 100s}), std::invalid_argument);
    LLD_CHECK_THROWS(playlist.add({"Silence", 0s}), std::invalid_argument);
    LLD_CHECK(playlist.size() == 0);
    LLD_CHECK_THROWS(playlist.remove_at(0), std::out_of_range);
    LLD_CHECK_THROWS(Playlist{""}, std::invalid_argument);
    LLD_CHECK_THROWS((Chart{"Top", {{{"Hit", 100s}, -1}}}), std::invalid_argument);
}
// [/snippet:tests]
