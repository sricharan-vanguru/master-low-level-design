// PRC-08 task 3: tests for what the refactoring changed on purpose. Copying
// is a compile error now (checked by static_assert, since a test cannot run
// code that does not compile), and a move keeps found pointers valid.
#include "lld_test.hpp"
#include "playlist.hpp"

#include <type_traits>
#include <utility>

using namespace prc_refactor_playlist;

static_assert(!std::is_copy_constructible_v<Playlist>);
static_assert(!std::is_copy_assignable_v<Playlist>);
static_assert(std::is_nothrow_move_constructible_v<Playlist>);

LLD_TEST(a_move_takes_the_tracks_and_keeps_pointers_valid) {
    Playlist first;
    const Track* song = first.add("Song", 200);
    Playlist second = std::move(first);
    LLD_CHECK(second.find("Song") == song);  // the same Track, not a copy
    LLD_CHECK_EQ(second.total_seconds(), 200);
    first.clear();  // a moved-from Playlist is valid; clear() makes it empty for sure
    LLD_CHECK_EQ(first.size(), 0u);
}

LLD_TEST(move_assignment_frees_the_old_tracks) {
    // Under AddressSanitizer, a leaked "Old" Track would fail this run.
    Playlist target;
    target.add("Old", 1);
    Playlist source;
    source.add("New", 2);
    target = std::move(source);
    LLD_CHECK(target.find("Old") == nullptr);
    LLD_CHECK(target.find("New") != nullptr);
}
