#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "add_course.hpp"
#include "add_student.hpp"
#include "drop_student.hpp"
#include "enroll_student.hpp"
#include "lld_test.hpp"
#include "memory_gateways.hpp"
#include "report_course.hpp"

// [snippet:interactor-tests]
// Each interactor is tested alone, built with only the gateways its
// constructor asks for.
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_EQ(actual, expected) records one
// if the two values differ. They come from the site's test header,
// lld_test.hpp.
// namespace { ... } with no name keeps the helper private to this file.
namespace {

// A fake notifier that remembers every message instead of sending it, so
// a test can check who was told what.
struct RecordingNotifier final : use_cases::Notifier {
    std::vector<std::pair<std::string, std::string>> sent;  // (to, text)
    // emplace_back builds the (to, text) pair in place at the end of the
    // vector. std::string{text} copies the text, because a string_view
    // only borrows text that may be gone after notify returns.
    void notify(const entities::StudentId& to, std::string_view text) override {
        sent.emplace_back(to, std::string{text});
    }
};

}  // namespace

// Builds AddStudent with nothing but a student gateway: that is all it
// asks for. Proves the first add of S1 succeeds and a second add with the
// same id is refused, even with a different name.
LLD_TEST(adding_a_student_needs_only_the_student_gateway) {
    adapters::MemoryStudents students;
    use_cases::AddStudent add_student{students};
    LLD_CHECK(add_student.execute({"S1", "Ada Lovelace"}).status ==
              use_cases::AddStudentStatus::added);
    LLD_CHECK(add_student.execute({"S1", "Someone Else"}).status ==
              use_cases::AddStudentStatus::already_exists);
}

// One course with one seat, one student. Proves enroll returns seated
// with the request's ids echoed, that the change reached the store (a
// fresh find shows S1 seated), and that exactly one message was sent.
LLD_TEST(enrolling_saves_the_course_tells_the_student_and_echoes_the_request) {
    adapters::MemoryCourses courses;
    adapters::MemoryStudents students;
    RecordingNotifier notifier;
    courses.add(entities::Course{"CS101", "Software Design", 1});
    students.add(entities::Student{"S1", "Ada Lovelace"});

    use_cases::EnrollStudent enroll{students, courses, notifier};
    const use_cases::EnrollResponse response = enroll.execute({"S1", "CS101"});
    LLD_CHECK(response.status == use_cases::EnrollStatus::seated);
    LLD_CHECK_EQ(response.student, std::string{"S1"});
    LLD_CHECK_EQ(response.course, std::string{"CS101"});

    // A new copy from the store. `stored &&` checks it is not empty before
    // `->` reads it; && stops at the first false, so an empty optional is
    // never read.
    const std::optional<entities::Course> stored = courses.find("CS101");
    LLD_CHECK(stored && stored->seated() == std::vector<std::string>{"S1"});
    LLD_CHECK_EQ(notifier.sent.size(), std::size_t{1});
}

// One seat: S1 takes it and S2 is waitlisted. Proves that when S1 drops,
// S2 is promoted, the response names S2, and the last message went to S2.
LLD_TEST(dropping_a_seat_promotes_and_tells_the_first_waiting_student) {
    adapters::MemoryCourses courses;
    adapters::MemoryStudents students;
    RecordingNotifier notifier;
    courses.add(entities::Course{"CS101", "Software Design", 1});
    students.add(entities::Student{"S1", "Ada Lovelace"});
    students.add(entities::Student{"S2", "Grace Hopper"});
    use_cases::EnrollStudent enroll{students, courses, notifier};
    // Setup only: the responses are not needed, so they are not stored.
    enroll.execute({"S1", "CS101"});
    enroll.execute({"S2", "CS101"});

    use_cases::DropStudent drop{courses, notifier};  // no student gateway needed
    const use_cases::DropResponse response = drop.execute({"S1", "CS101"});
    LLD_CHECK(response.status == use_cases::DropStatus::left_seat);
    // Comparing with an optional holding "S2" is true only if promoted is
    // not empty and holds "S2".
    LLD_CHECK(response.promoted == std::optional<std::string>{"S2"});
    // back() is the last message sent; .first is who it went to.
    LLD_CHECK_EQ(notifier.sent.back().first, std::string{"S2"});
}

// Proves ReportCourse can be built from const references only (so it can
// never write), finds an existing empty course with the right capacity,
// and reports nothing for an unknown code.
LLD_TEST(a_report_reads_through_const_gateways) {
    adapters::MemoryCourses courses;
    adapters::MemoryStudents students;
    courses.add(entities::Course{"CS101", "Software Design", 2});
    // Read-only names for the same two stores: through these, only const
    // functions such as find can be called.
    const adapters::MemoryCourses& read_courses = courses;
    const adapters::MemoryStudents& read_students = students;

    const use_cases::ReportCourse report{read_courses, read_students};
    const use_cases::ReportResponse found = report.execute({"CS101"});
    LLD_CHECK(found.report.has_value());
    LLD_CHECK(found.report && found.report->capacity == 2 && found.report->seated.empty());
    LLD_CHECK(!report.execute({"CS999"}).report.has_value());
}
// [/snippet:interactor-tests]
