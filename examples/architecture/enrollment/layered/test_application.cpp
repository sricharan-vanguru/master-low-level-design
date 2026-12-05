#include <sstream>
#include <string>

#include "enrollment_service.hpp"
#include "lld_test.hpp"
#include "mail_outbox.hpp"
#include "memory_store.hpp"

// [snippet:application-tests]
// The application is tested with the real infrastructure classes: here
// they are in memory, so that is cheap, but the test cannot choose them.
namespace {

// The fixture builds the same stack as main, bottom up, but the outbox
// writes into a string stream, `sent`, that the tests read back with
// sent.str(). Members are created in the order they are declared, so each
// one exists before the next one borrows it. The constructor adds one
// course with one seat and two students.
struct Office {
    infrastructure::MemoryStore store;
    std::ostringstream sent;
    infrastructure::MailOutbox mail{sent};
    application::EnrollmentService service{store, mail};

    Office() {
        service.add_course("CS101", 1, "Software Design");
        service.add_student("S1", "Ada Lovelace");
        service.add_student("S2", "Grace Hopper");
    }
};

}  // namespace

// S1 takes the only seat and S2 is waitlisted at position 1. Proves the two
// results and the exact text of the two notifications the service sent.
LLD_TEST(enrolling_tells_the_student_where_they_stand) {
    Office office;
    LLD_CHECK(office.service.enroll("S1", "CS101").status == application::EnrollStatus::seated);
    const application::EnrollResult waiting = office.service.enroll("S2", "CS101");
    LLD_CHECK(waiting.status == application::EnrollStatus::waitlisted);
    LLD_CHECK_EQ(waiting.position, std::size_t{1});
    LLD_CHECK_EQ(office.sent.str(),
                 std::string{"notify S1: you have a seat in CS101 Software Design\n"
                             "notify S2: you are number 1 on the waitlist for CS101 "
                             "Software Design\n"});
}

// S1 seated, S2 waiting; S1 drops. Proves S2 is promoted, S2 alone is told,
// and the report (read through `->`, because it is a std::optional) shows
// Grace Hopper, S2's name, in the one seat.
LLD_TEST(a_dropped_seat_is_offered_and_the_student_told) {
    Office office;
    office.service.enroll("S1", "CS101");
    office.service.enroll("S2", "CS101");
    office.sent.str("");  // empty the captured mail, so only the drop's mail is checked
    const application::DropResult dropped = office.service.drop("S1", "CS101");
    LLD_CHECK(dropped.status == application::DropStatus::left_seat);
    LLD_CHECK(dropped.promoted == std::optional<std::string>{"S2"});
    LLD_CHECK_EQ(office.sent.str(),
                 std::string{"notify S2: a seat opened; you are enrolled in CS101 Software Design\n"});
    const std::optional<application::CourseReport> report = office.service.report("CS101");
    LLD_CHECK(report.has_value());
    LLD_CHECK_EQ(report->seated.size(), std::size_t{1});
    LLD_CHECK_EQ(report->seated[0].name, std::string{"Grace Hopper"});
}

// Every refusal the application adds: unknown student, unknown course (for
// enroll, drop, and report), a capacity of 0, and a duplicate course code.
// The last check proves that none of them sent any mail.
LLD_TEST(unknown_students_and_courses_are_refused_without_mail) {
    Office office;
    LLD_CHECK(office.service.enroll("S9", "CS101").status ==
              application::EnrollStatus::no_such_student);
    LLD_CHECK(office.service.enroll("S1", "CS999").status ==
              application::EnrollStatus::no_such_course);
    LLD_CHECK(office.service.drop("S1", "CS999").status == application::DropStatus::no_such_course);
    LLD_CHECK(office.service.add_course("CS102", 0, "Empty") ==
              application::AddCourseResult::invalid_capacity);
    LLD_CHECK(office.service.add_course("CS101", 5, "Again") ==
              application::AddCourseResult::already_exists);
    LLD_CHECK(!office.service.report("CS999").has_value());
    LLD_CHECK(office.sent.str().empty());
}
// [/snippet:application-tests]
