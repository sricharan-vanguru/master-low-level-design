#include <sstream>
#include <string>

#include "lld_test.hpp"
#include "mvc.hpp"

namespace {

domain::Course course(int capacity) {
    return domain::Course{*domain::CourseCode::parse("CS101"), "Software Design", capacity};
}

}  // namespace

// [snippet:mvc-tests]
// The controller is tested through the real view, by reading the text it
// printed: the view is a concrete class, not an interface.
// LLD_TEST, LLD_CHECK, and LLD_CHECK_EQ are the site's test macros from
// lld_test.hpp. The view writes into a std::ostringstream, and out.str()
// returns everything written so far as one string.

// After "enroll S1", the model holds S1, and the text is exactly the
// redrawn screen followed by the message. No first paint appears, because
// this test never calls view.render(). The four string pieces are joined
// into one string by the compiler (adjacent literals are concatenated).
LLD_TEST(the_controller_changes_the_model_and_the_view_redraws_itself) {
    model::Roster roster{course(2)};
    std::ostringstream out;
    mvc::RosterView view{roster, out};
    mvc::RosterController controller{roster, view};
    controller.handle("enroll S1");
    LLD_CHECK(roster.course().contains(*domain::StudentId::parse("S1")));
    LLD_CHECK_EQ(out.str(), std::string{"CS101 Software Design, 1 of 2 seats taken\n"
                                         "  seated:  S1\n"
                                         "  waiting: none\n"
                                         "-- S1 has a seat\n"});
}

// "list" is not a command, so the model is not called and does not
// announce a change: the only text is the message, with no screen.
LLD_TEST(an_unknown_command_reaches_only_the_view) {
    model::Roster roster{course(2)};
    std::ostringstream out;
    mvc::RosterView view{roster, out};
    mvc::RosterController controller{roster, view};
    controller.handle("list");
    LLD_CHECK_EQ(out.str(), std::string{"-- unknown command 'list'; try enroll S1 or drop S1\n"});
}
// [/snippet:mvc-tests]
