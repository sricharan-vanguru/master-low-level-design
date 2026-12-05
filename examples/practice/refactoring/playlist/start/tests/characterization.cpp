// PRC-08 task 3: characterization tests. They pin what callers can see:
// order, refusals, totals, and that a pointer from find() stays valid while
// other tracks come and go. They never copy a Playlist, because in the start
// code that is a double delete. The same file is built against start/ and
// against solution/; under AddressSanitizer a leak or double delete in any of
// these paths fails the run.
#include "lld_test.hpp"
#include "playlist.hpp"

#include <stdexcept>
#include <string>
#include <vector>

using namespace prc_refactor_playlist;

LLD_TEST(keeps_tracks_in_the_order_added) {
    Playlist list;
    list.add("Intro", 60);
    list.add("Song", 200);
    list.add("Outro", 45);
    LLD_CHECK_EQ(list.size(), 3u);
    LLD_CHECK_EQ(list.total_seconds(), 305);
    LLD_CHECK(list.titles() == (std::vector<std::string>{"Intro", "Song", "Outro"}));
}

LLD_TEST(add_returns_the_same_track_that_find_returns) {
    Playlist list;
    const Track* added = list.add("Song", 200);
    LLD_CHECK(added == list.find("Song"));
    LLD_CHECK_EQ(added->seconds, 200);
    LLD_CHECK(list.find("Missing") == nullptr);
}

LLD_TEST(refusals_leave_the_playlist_unchanged) {
    Playlist list;
    list.add("Song", 200);
    LLD_CHECK_THROWS(list.add("", 10), std::invalid_argument);
    LLD_CHECK_THROWS(list.add("Short", 0), std::invalid_argument);
    LLD_CHECK_THROWS(list.add("Song", 99), std::invalid_argument);
    LLD_CHECK_EQ(list.size(), 1u);
    LLD_CHECK_EQ(list.find("Song")->seconds, 200);  // not replaced by the duplicate
}

LLD_TEST(a_found_pointer_survives_other_adds_and_removes) {
    Playlist list;
    list.add("First", 10);
    const Track* kept = list.add("Kept", 123);
    for (int i = 0; i < 100; ++i) {
        list.add("Filler " + std::to_string(i), 1);  // the vector grows and moves its pointers
    }
    LLD_CHECK(list.remove("First"));
    LLD_CHECK(kept == list.find("Kept"));
    LLD_CHECK_EQ(kept->seconds, 123);
    LLD_CHECK_EQ(kept->title, std::string("Kept"));
}

LLD_TEST(remove_and_clear) {
    Playlist list;
    list.add("A", 1);
    list.add("B", 2);
    list.add("C", 3);
    LLD_CHECK(list.remove("B"));
    LLD_CHECK(!list.remove("B"));
    LLD_CHECK(list.titles() == (std::vector<std::string>{"A", "C"}));
    list.clear();
    LLD_CHECK_EQ(list.size(), 0u);
    LLD_CHECK_EQ(list.total_seconds(), 0);
    list.add("A", 5);  // a cleared playlist can be used again, and titles are free again
    LLD_CHECK_EQ(list.size(), 1u);
}
