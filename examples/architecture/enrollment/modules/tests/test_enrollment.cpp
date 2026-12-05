#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "enrollment/enrollment.hpp"
#include "lld_test.hpp"
#include "students/directory.hpp"

// [snippet:enrollment-tests]
// The enrollment module is tested through its public interface, with
// the real students module and a listener that records events. The
// notifications module is not linked.
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) records one if
// the two values differ. They come from the site's test header, lld_test.hpp.
// namespace { ... } with no name keeps the helper private to this file.
namespace {

// The shared setup for every test: two registered students (S1, S2), one
// course with a single seat, and a listener that copies each event into
// `events` so a test can inspect what was announced.
struct Office {
    // Members are built in the order they are written, so directory exists
    // before registrar borrows it, and is destroyed after it.
    students::Directory directory;
    enrollment::Enrollment registrar{directory};
    std::vector<enrollment::Event> events;

    Office() {
        // Setup only: add and add_course return results these tests do not
        // check.
        directory.add("S1", "Ada Lovelace");
        directory.add("S2", "Grace Hopper");
        registrar.add_course("CS101", 1, "Software Design");
        // [this] lets the lambda reach this Office's events. That is safe
        // because an Office cannot be copied or moved (its Enrollment
        // member cannot), so `this` never changes while the lambda lives.
        registrar.subscribe([this](const enrollment::Event& event) { events.push_back(event); });
    }
};

}  // namespace

// S1 takes the only seat and S2 is waitlisted. Proves two events were
// announced, a Seated first and then a Waitlisted for S2 at position 1.
LLD_TEST(enrolling_announces_a_seat_or_a_waitlist_place) {
    Office office;
    office.registrar.enroll("S1", "CS101");
    office.registrar.enroll("S2", "CS101");
    LLD_CHECK_EQ(office.events.size(), std::size_t{2});
    // holds_alternative asks "is the event inside this variant a Seated?".
    LLD_CHECK(std::holds_alternative<enrollment::Seated>(office.events[0]));
    // get_if takes the variant's address and returns a pointer to the
    // Waitlisted inside, or nullptr if it holds another kind. Checking
    // nullptr first (&& stops at the first false) makes the reads safe.
    const auto* waiting = std::get_if<enrollment::Waitlisted>(&office.events[1]);
    LLD_CHECK(waiting != nullptr && waiting->student == "S2" && waiting->position == 1);
}

// S1 seated, S2 waiting; then S1 drops. Proves the result names S2 as
// promoted and the last event announced is a Promoted for S2.
LLD_TEST(a_dropped_seat_announces_the_promotion) {
    Office office;
    office.registrar.enroll("S1", "CS101");
    office.registrar.enroll("S2", "CS101");
    const enrollment::DropResult dropped = office.registrar.drop("S1", "CS101");
    LLD_CHECK(dropped.status == enrollment::DropStatus::left_seat);
    LLD_CHECK(dropped.promoted == std::optional<std::string>{"S2"});
    const auto* promoted = std::get_if<enrollment::Promoted>(&office.events.back());
    LLD_CHECK(promoted != nullptr && promoted->student == "S2");
}

// S9 was never added to the directory. Proves enroll refuses with
// no_such_student, and that a refusal announces nothing.
LLD_TEST(unknown_students_are_refused_by_asking_the_students_module) {
    Office office;
    LLD_CHECK(office.registrar.enroll("S9", "CS101").status ==
              enrollment::EnrollStatus::no_such_student);
    LLD_CHECK(office.events.empty());
}

// Proves the report shows one seated student and that their name,
// "Ada Lovelace", came from the students module: enrollment stores only
// the id "S1".
LLD_TEST(the_report_takes_names_from_the_students_module) {
    Office office;
    office.registrar.enroll("S1", "CS101");
    const std::optional<enrollment::CourseReport> report = office.registrar.report("CS101");
    // If has_value() failed, the next lines would read an empty optional;
    // that cannot happen here, because CS101 was added in the setup.
    LLD_CHECK(report.has_value());
    LLD_CHECK_EQ(report->seated.size(), std::size_t{1});
    LLD_CHECK_EQ(report->seated[0].name, std::string{"Ada Lovelace"});
}
// [/snippet:enrollment-tests]

LLD_TEST(an_empty_listener_is_refused_when_subscribing) {
    Office office;
    LLD_CHECK_THROWS(office.registrar.subscribe(enrollment::Listener{}), std::invalid_argument);
}
