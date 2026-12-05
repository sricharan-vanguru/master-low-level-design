#include <string>
#include <vector>

#include "lld_test.hpp"
#include "mvvm.hpp"

namespace {

domain::Course course(int capacity) {
    return domain::Course{*domain::CourseCode::parse("CS101"), "Software Design", capacity};
}

}  // namespace

// [snippet:view-model-tests]
// LLD_TEST, LLD_CHECK, and LLD_CHECK_EQ are the site's test macros from
// lld_test.hpp (see the presenter tests). course(capacity) builds CS101.

// No view exists here. The test does what a view would (write
// student_text, run a command) and reads the properties back. In a
// one-seat course, S1 gets the seat and S2 must wait: screen line 1 is
// the seated line, line 2 the waiting line.
LLD_TEST(the_view_model_is_tested_through_its_properties_with_no_view) {
    model::Roster roster{course(1)};
    mvvm::RosterViewModel view_model{roster};
    view_model.student_text().set("S1");
    view_model.enroll();
    LLD_CHECK_EQ(view_model.screen().get()[1], std::string{"  seated:  S1"});
    LLD_CHECK_EQ(view_model.message().get(), std::string{"S1 has a seat"});

    view_model.student_text().set("S2");
    view_model.enroll();
    LLD_CHECK_EQ(view_model.screen().get()[2], std::string{"  waiting: S2"});
    LLD_CHECK_EQ(view_model.message().get(), std::string{"S2 is waiting, position 1"});
}

// Counts how often the screen property notifies. The first enroll seats
// S1, so the screen changes once. The second is refused as
// already_in_course, so the roster announces nothing and the count stays 1.
LLD_TEST(a_property_notifies_only_when_it_changes) {
    model::Roster roster{course(1)};
    mvvm::RosterViewModel view_model{roster};
    // The lambda captures `screens` by reference ([&]) and adds one each
    // time it runs. Keeping `binding` alive keeps it connected until the
    // end of the test.
    int screens = 0;
    const ui::Subscription binding = view_model.screen().subscribe([&] { ++screens; });
    view_model.student_text().set("S1");
    view_model.enroll();
    view_model.enroll();  // already in the course: the model does not change
    LLD_CHECK_EQ(screens, 1);
}

// "x" is not an id, so both enrolls set the same error message. Because
// enroll clears the message first, the second identical message is still
// a change and is announced. The listener skips the empty "clear" value,
// as the terminal view does, so it records the error exactly twice.
LLD_TEST(the_same_message_twice_is_announced_twice) {
    model::Roster roster{course(1)};
    mvvm::RosterViewModel view_model{roster};
    std::vector<std::string> shown;
    const ui::Subscription binding = view_model.message().subscribe([&] {
        if (!view_model.message().get().empty()) shown.push_back(view_model.message().get());
    });
    view_model.student_text().set("x");
    view_model.enroll();
    view_model.enroll();
    LLD_CHECK_EQ(shown.size(), std::size_t{2});
}
// [/snippet:view-model-tests]
