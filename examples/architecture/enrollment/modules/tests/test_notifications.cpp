#include <sstream>
#include <string>

#include "enrollment/events.hpp"
#include "lld_test.hpp"
#include "notifications/mailer.hpp"

// [snippet:notification-tests]
// The notifications module is tested with events made by hand. No
// course, seat, or student has to exist: the events are the contract.
// LLD_TEST(name) defines one test; LLD_CHECK_EQ(actual, expected) records
// a failure if the two differ. Both come from lld_test.hpp.

// Sends one event of each kind and proves each becomes exactly one line,
// in order, with the right wording. A std::ostringstream is an output
// stream that writes into a string, so sent.str() returns everything the
// mailer wrote.
LLD_TEST(each_event_becomes_one_message) {
    std::ostringstream sent;
    notifications::Mailer mailer{sent};
    // Each struct, such as Seated{student, course_code, course_title},
    // converts to an Event on the way into on().
    mailer.on(enrollment::Seated{"S1", "CS101", "Software Design"});
    mailer.on(enrollment::Waitlisted{"S2", "CS101", "Software Design", 3});
    mailer.on(enrollment::Promoted{"S2", "CS101", "Software Design"});
    // String literals written next to each other join into one string, so
    // this is a single expected text of three lines.
    LLD_CHECK_EQ(sent.str(),
                 std::string{"notify S1: you have a seat in CS101 Software Design\n"
                             "notify S2: you are number 3 on the waitlist for CS101 "
                             "Software Design\n"
                             "notify S2: a seat opened; you are enrolled in CS101 "
                             "Software Design\n"});
}
// [/snippet:notification-tests]
