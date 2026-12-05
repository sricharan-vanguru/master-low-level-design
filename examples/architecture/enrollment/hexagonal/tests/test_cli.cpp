#include <sstream>
#include <string>
#include <vector>

#include "cli.hpp"
#include "enrollment_service.hpp"
#include "lld_test.hpp"
#include "memory_courses.hpp"
#include "memory_students.hpp"
#include "stream_notifier.hpp"

// [snippet:cli-tests]
// The CLI adapter with the real core and in-memory adapters: adding a
// driving adapter changed nothing in the core.
//
// LLD_TEST(name) defines one test; LLD_CHECK(condition) fails if the
// condition is false; LLD_CHECK_EQ(actual, expected) fails, printing
// both, unless they are equal. They come from lld_test.hpp.
namespace {

// The whole program in miniature: real core, in-memory stores, and
// three std::ostringstream objects, streams that write into a string a
// test can read back with str(). `mail` catches the notifications;
// `out` and `err` are the CLI's two streams. Members are built in
// declaration order, so `mail` exists before the notifier borrows it.
// The setup is the core tests' one: CS101 with one seat, S1 and S2.
struct Office {
    adapters::MemoryCourses courses;
    adapters::MemoryStudents students;
    std::ostringstream mail;
    adapters::StreamNotifier notifier{mail};
    core::EnrollmentService service{courses, students, notifier};
    std::ostringstream out;
    std::ostringstream err;

    Office() {
        service.add_course("CS101", 1, "Software Design");
        service.add_student("S1", "Ada Lovelace");
        service.add_student("S2", "Grace Hopper");
    }

    // A test writes office.run({"enroll", "S1", "CS101"}): the brace list
    // builds the vector, which then converts to the span run_cli takes.
    // The vector lives until run returns, so the span stays valid.
    adapters::ExitStatus run(std::vector<std::string> args) {
        return adapters::run_cli(service, args, out, err);
    }
};

}  // namespace

// S1 takes the one seat (ok), S2 is waitlisted at 1 (ok), S2 again is
// refused (exit status refused), and dropping S1 promotes S2 (ok). The
// last check reads everything written to `out`: one line per command.
// The two string literals side by side are joined into one string.
LLD_TEST(the_cli_reports_with_short_words_and_exit_statuses) {
    Office office;
    LLD_CHECK(office.run({"enroll", "S1", "CS101"}) == adapters::ExitStatus::ok);
    LLD_CHECK(office.run({"enroll", "S2", "CS101"}) == adapters::ExitStatus::ok);
    LLD_CHECK(office.run({"enroll", "S2", "CS101"}) == adapters::ExitStatus::refused);
    LLD_CHECK(office.run({"drop", "S1", "CS101"}) == adapters::ExitStatus::ok);
    LLD_CHECK_EQ(office.out.str(), std::string{"seated\nwaitlisted 1\nrefused already-waitlisted\n"
                                               "left-seat promoted S2\n"});
}

// "report" is a console command but not a CLI one: usage status, nothing
// on `out`, and a usage message on `err`.
LLD_TEST(the_cli_rejects_unknown_commands_with_a_usage_status) {
    Office office;
    LLD_CHECK(office.run({"report", "CS101"}) == adapters::ExitStatus::usage);
    LLD_CHECK(office.out.str().empty());
    LLD_CHECK(!office.err.str().empty());
}
// [/snippet:cli-tests]
