#include <sstream>
#include <string>
#include <type_traits>

#include "app.hpp"
#include "config.hpp"
#include "lld_test.hpp"

// The members of App refer to each other, so App must not be copied or
// moved. The unique_ptr member alone would block copying but not moving.
static_assert(!std::is_copy_constructible_v<app::App>);
static_assert(!std::is_move_constructible_v<app::App>);

namespace {

// Runs the commands that seat one student, through the whole graph.
std::string seat_one_student(app::App& application) {
    std::string replies;
    replies += application.run("course CS101 1 Software Design") + '\n';
    replies += application.run("student S1 Ada Lovelace") + '\n';
    replies += application.run("enroll S1 CS101") + '\n';
    return replies;
}

}  // namespace

// [snippet:app-tests]
// Wiring tests: they build the real graph, as main does, and check that
// a command reaches the core and the chosen notifier.
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_EQ(actual, expected) records
// one if the two are not equal (==) and prints both. They come from the
// site's small test header, lld_test.hpp. seat_one_student, a helper above
// this snippet, sends three commands (add a one-seat CS101, add S1, enroll
// S1) and returns the three replies joined, one per line.
//
// The stream notifier: proves the one notification reaches the stream the
// App was given, and the enroll reply is among the replies. find returns
// std::string::npos when the text is not there.
LLD_TEST(the_default_graph_sends_notifications_to_the_stream) {
    std::ostringstream out;
    app::App application{app::Config{app::NotifierChoice::stream}, out};
    const std::string replies = seat_one_student(application);
    LLD_CHECK_EQ(out.str(), std::string{"notify S1: you have a seat in CS101 Software Design\n"});
    LLD_CHECK(replies.find("ok: S1 enrolled in CS101") != std::string::npos);
}

// Two graphs built side by side, one per choice. Proves that swapping the
// notifier changes nothing the console replies, and that the silent one
// writes nothing at all.
LLD_TEST(the_silent_graph_gives_the_same_replies_and_no_notifications) {
    std::ostringstream loud_out;
    std::ostringstream silent_out;
    app::App loud{app::Config{app::NotifierChoice::stream}, loud_out};
    app::App silent{app::Config{app::NotifierChoice::none}, silent_out};
    LLD_CHECK_EQ(seat_one_student(silent), seat_one_student(loud));
    LLD_CHECK(silent_out.str().empty());
}

// Two Apps share one output stream but nothing else. A course added
// through `first` must not exist in `second`: each App owns its own
// stores, so nothing is hidden in a global.
LLD_TEST(two_graphs_share_no_state) {
    std::ostringstream out;
    app::App first{app::Config{app::NotifierChoice::none}, out};
    app::App second{app::Config{app::NotifierChoice::none}, out};
    seat_one_student(first);
    LLD_CHECK_EQ(second.run("report CS101"), std::string{"refused: no course CS101"});
}
// [/snippet:app-tests]
