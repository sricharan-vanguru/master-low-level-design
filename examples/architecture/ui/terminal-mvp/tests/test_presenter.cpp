#include <string>
#include <vector>

#include "lld_test.hpp"
#include "mvp.hpp"

namespace {

// [snippet:fake-view]
// Records what the presenter asked for, instead of drawing it.
// It implements the same interface as the terminal view, so the presenter
// cannot tell the difference. Each call is kept in order: screens[0] is
// the first screen shown, screens[0][0] its first line. The members are
// public so a test can read them directly.
class FakeView final : public mvp::RosterView {
public:
    std::vector<std::vector<std::string>> screens;  // every screen, in order
    std::vector<std::string> messages;              // every message, in order

    void show_screen(const std::vector<std::string>& lines) override { screens.push_back(lines); }
    void show_message(const std::string& text) override { messages.push_back(text); }
};
// [/snippet:fake-view]

domain::Course course(int capacity) {
    return domain::Course{*domain::CourseCode::parse("CS101"), "Software Design", capacity};
}
domain::StudentId student(const char* text) { return *domain::StudentId::parse(text); }

}  // namespace

// [snippet:presenter-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false. LLD_CHECK_EQ(actual, expected) records a
// failure unless the two are equal, and prints both values when they are
// not. They come from the site's small test header, lld_test.hpp. The
// helpers course(capacity) and student(text) build a CS101 course and a
// valid id. Every test builds its own roster, fake view, and presenter.

// start paints exactly once and says nothing: one screen, the right first
// line, and no message. std::size_t{1} gives the 1 the same type as
// size(), so LLD_CHECK_EQ compares like with like.
LLD_TEST(start_shows_the_roster_once) {
    model::Roster roster{course(2)};
    FakeView view;
    mvp::RosterPresenter presenter{roster, view};
    presenter.start();
    LLD_CHECK_EQ(view.screens.size(), std::size_t{1});
    LLD_CHECK_EQ(view.screens[0][0], std::string{"CS101 Software Design, 0 of 2 seats taken"});
    LLD_CHECK(view.messages.empty());
}

// A successful enroll causes one redraw (through the subscription) and one
// message: two screens in total, the second showing S1 seated
// (screens[1][1] is its second line), and exactly the one message.
LLD_TEST(a_seat_redraws_the_screen_then_says_so) {
    model::Roster roster{course(2)};
    FakeView view;
    mvp::RosterPresenter presenter{roster, view};
    presenter.start();
    presenter.enroll_requested("S1");
    LLD_CHECK_EQ(view.screens.size(), std::size_t{2});
    LLD_CHECK_EQ(view.screens[1][1], std::string{"  seated:  S1"});
    LLD_CHECK(view.messages == std::vector<std::string>{"S1 has a seat"});
}

// "s9" is not an id (ids start with a capital S), so the model is never
// called: still only the first screen, nobody seated, and the reason as
// the only message.
LLD_TEST(a_bad_id_changes_nothing_and_says_why) {
    model::Roster roster{course(2)};
    FakeView view;
    mvp::RosterPresenter presenter{roster, view};
    presenter.start();
    presenter.enroll_requested("s9");
    LLD_CHECK_EQ(view.screens.size(), std::size_t{1});
    LLD_CHECK(roster.course().seated().empty());
    LLD_CHECK(view.messages == std::vector<std::string>{"'s9' is not a student id, such as S1"});
}

// The roster is changed directly, not through the presenter. The
// presenter still redraws, because it observes the model, and shows no
// message, because it did not make the request.
LLD_TEST(a_change_made_elsewhere_still_redraws) {
    model::Roster roster{course(2)};
    FakeView view;
    mvp::RosterPresenter presenter{roster, view};
    presenter.start();
    roster.enroll(student("S4"));  // another screen, or a test, changes the model
    LLD_CHECK_EQ(view.screens.size(), std::size_t{2});
    LLD_CHECK(view.messages.empty());
}
// [/snippet:presenter-tests]

// [snippet:exercise-answer]
// A one-seat course with S1 seated and S2 waiting, set up before start()
// so those two changes are not recorded. Dropping S1 promotes S2: one new
// screen (S2 seated, nobody waiting) and the message about S1.
LLD_TEST(a_drop_that_promotes_shows_the_new_roster_and_who_left) {
    model::Roster roster{course(1)};
    roster.enroll(student("S1"));
    roster.enroll(student("S2"));  // waiting
    FakeView view;
    mvp::RosterPresenter presenter{roster, view};
    presenter.start();
    presenter.drop_requested("S1");
    LLD_CHECK_EQ(view.screens.size(), std::size_t{2});
    LLD_CHECK_EQ(view.screens[1][1], std::string{"  seated:  S2"});
    LLD_CHECK_EQ(view.screens[1][2], std::string{"  waiting: none"});
    LLD_CHECK(view.messages == std::vector<std::string>{"S1 left CS101"});
}

// S7 is in neither list, so the course answers not_in_course, the roster
// announces nothing, and only the message appears.
LLD_TEST(dropping_someone_absent_changes_nothing) {
    model::Roster roster{course(1)};
    FakeView view;
    mvp::RosterPresenter presenter{roster, view};
    presenter.start();
    presenter.drop_requested("S7");
    LLD_CHECK_EQ(view.screens.size(), std::size_t{1});
    LLD_CHECK(view.messages == std::vector<std::string>{"S7 is not in CS101"});
}
// [/snippet:exercise-answer]
