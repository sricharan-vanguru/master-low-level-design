#include <string>
#include <utility>
#include <vector>

#include "enrollment_service.hpp"
#include "lld_test.hpp"
#include "memory_courses.hpp"
#include "memory_students.hpp"

// [snippet:core-tests]
// The core is tested through its driving port, with in-memory driven
// adapters and a notifier that records instead of sending. No console,
// no text commands, no output stream.
//
// The test helpers come from the site's small test header, lld_test.hpp:
// LLD_TEST(name) defines one test, LLD_CHECK(condition) records a
// failure if the condition is false, and LLD_CHECK_EQ(actual, expected)
// records a failure, and prints both values, unless they are equal.
//
// namespace { ... } with no name keeps these helpers private to this file.
namespace {

// A test double for the Notifier port: instead of delivering a message,
// it writes it down, so a test can ask afterwards who was told what.
// A struct's members and base class are public by default.
struct RecordingNotifier final : core::Notifier {
    std::vector<std::pair<std::string, std::string>> sent;  // (to, text)
    void notify(const domain::StudentId& to, std::string_view text) override {
        // emplace_back builds the (to, text) pair in place at the end of
        // the vector. std::string{text} copies the characters, because the
        // string_view is only valid during this call.
        sent.emplace_back(to, std::string{text});
    }
};

// A small composition root for one test: real in-memory stores, the
// recording notifier, and the service wired to them. Members are built
// in the order they are declared, so the three adapters exist before
// `service` takes references to them; that order matters. Every test
// starts from the same state: CS101 with ONE seat, and students S1 and
// S2 registered. The constructor ignores the results; they are known.
struct Office {
    adapters::MemoryCourses courses;
    adapters::MemoryStudents students;
    RecordingNotifier notifier;
    core::EnrollmentService service{courses, students, notifier};

    Office() {
        service.add_course("CS101", 1, "Software Design");
        service.add_student("S1", "Ada Lovelace");
        service.add_student("S2", "Grace Hopper");
    }
};

}  // namespace

// S1 takes the only seat. The test then reads the store directly, not
// the result, to prove the use case saved its change, and reads the
// recorder to prove exactly one message went to S1.
LLD_TEST(an_enrollment_is_saved_and_the_student_told) {
    Office office;
    LLD_CHECK(office.service.enroll("S1", "CS101").status == core::EnrollStatus::seated);
    const std::optional<domain::Course> stored = office.courses.find("CS101");
    // `&&` stops early if `stored` is empty, so `->` is used only when a
    // course is really there.
    LLD_CHECK(stored && stored->seated() == std::vector<std::string>{"S1"});
    // std::size_t{1} has the same unsigned type as size(), so the check
    // does not compare a signed number with an unsigned one.
    LLD_CHECK_EQ(office.notifier.sent.size(), std::size_t{1});
    // `.first` of the recorded pair is who was told.
    LLD_CHECK_EQ(office.notifier.sent[0].first, std::string{"S1"});
}

// S1 takes the only seat and S2 goes on the waitlist. When S1 drops, S2
// must be promoted: in the result, in the store, and in the last
// message sent (`.back()` is the newest entry; `.second` is its text).
LLD_TEST(a_freed_seat_goes_to_the_first_waiting_student) {
    Office office;
    office.service.enroll("S1", "CS101");
    office.service.enroll("S2", "CS101");
    const core::DropResult dropped = office.service.drop("S1", "CS101");
    LLD_CHECK(dropped.promoted == std::optional<std::string>{"S2"});
    // find returns a temporary optional; using it and finishing with it in
    // one expression is safe, because it lives until the end of that line.
    LLD_CHECK(office.courses.find("CS101")->seated() == std::vector<std::string>{"S2"});
    LLD_CHECK_EQ(office.notifier.sent.back().second,
                 std::string{"a seat opened; you are enrolled in CS101 Software Design"});
}

// Two refusals: S9 was never registered, and S1 is registered but holds
// no seat or waitlist place in CS101. Afterwards the course is still
// empty and the recorder holds no message: a refusal has no effects.
LLD_TEST(a_refused_request_changes_and_sends_nothing) {
    Office office;
    LLD_CHECK(office.service.enroll("S9", "CS101").status == core::EnrollStatus::no_such_student);
    LLD_CHECK(office.service.drop("S1", "CS101").status == core::DropStatus::not_in_course);
    LLD_CHECK(office.courses.find("CS101")->seated().empty());
    LLD_CHECK(office.notifier.sent.empty());
}
// [/snippet:core-tests]
