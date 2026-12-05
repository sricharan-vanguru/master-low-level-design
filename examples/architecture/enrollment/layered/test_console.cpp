#include <sstream>
#include <string>

#include "console.hpp"
#include "enrollment_service.hpp"
#include "lld_test.hpp"
#include "mail_outbox.hpp"
#include "memory_store.hpp"

// [snippet:console-tests]
// The console is tested for what only it does: reading text and
// writing replies. The rules were tested a layer down.
namespace {

// All four layers, wired as in main, with the mail captured in `sent`.
// It starts empty: each test adds what it needs through console commands.
struct Office {
    infrastructure::MemoryStore store;
    std::ostringstream sent;
    infrastructure::MailOutbox mail{sent};
    application::EnrollmentService service{store, mail};
    presentation::Console console{service};
};

}  // namespace

// Four kinds of bad text: an empty line, an unknown command, a missing
// argument, and a capacity that is not a whole number. Each gets its own
// reply, and the last check proves no course was created.
LLD_TEST(malformed_commands_are_refused_before_the_application_is_called) {
    Office office;
    LLD_CHECK_EQ(office.console.run(""), std::string{"refused: empty command"});
    LLD_CHECK_EQ(office.console.run("register S1"), std::string{"refused: unknown command register"});
    LLD_CHECK_EQ(office.console.run("enroll S1"),
                 std::string{"refused: usage: enroll <student> <course>"});
    LLD_CHECK_EQ(office.console.run("course CS101 2x Software Design"),
                 std::string{"refused: capacity must be a whole number of at least 1"});
    LLD_CHECK(!office.service.report("CS101").has_value());
}

// Sets up a one-seat course and two students through commands, then
// proves the console turns each result into exactly version 0's wording.
LLD_TEST(results_become_the_same_replies_as_version_0) {
    Office office;
    office.console.run("course CS101 1 Software Design");
    office.console.run("student S1 Ada Lovelace");
    office.console.run("student S2 Grace Hopper");
    LLD_CHECK_EQ(office.console.run("enroll S1 CS101"), std::string{"ok: S1 enrolled in CS101"});
    LLD_CHECK_EQ(office.console.run("enroll S2 CS101"),
                 std::string{"ok: S2 waitlisted for CS101 (position 1)"});
    LLD_CHECK_EQ(office.console.run("report CS101"),
                 std::string{"ok: CS101 Software Design, 1/1 seats taken\n"
                             "  seated: S1 Ada Lovelace\n"
                             "  waitlist: S2 Grace Hopper"});
}
// [/snippet:console-tests]
