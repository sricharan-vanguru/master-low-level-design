#include <sstream>
#include <string>

#include "lld_test.hpp"
#include "registrar.hpp"

// [snippet:tests]
// Version 0 can only be tested through its text commands: the rules,
// the data, and the notifications are all behind run().
namespace {

// A test fixture: a fresh registrar with one course of capacity 1 (CS101)
// and two students (S1, S2), so each test starts from the same state.
// std::ostringstream is an output stream that writes into a string, so a
// test can read the "sent" notifications back with mail.str().
struct Office {
    // Members are built in the order they are declared: `mail` exists
    // before `registrar` is given a reference to it, and is destroyed
    // after it. Swapping these two lines would hand over a stream that
    // does not exist yet.
    std::ostringstream mail;
    Registrar registrar{mail};

    // The setup commands' replies are ignored: run is not [[nodiscard]],
    // and the tests below check the replies that matter.
    Office() {
        registrar.run("course CS101 1 Software Design");
        registrar.run("student S1 Ada Lovelace");
        registrar.run("student S2 Grace Hopper");
    }
};

}  // namespace

// LLD_TEST(name) defines one test, and LLD_CHECK_EQ(actual, expected)
// records a failure if the two are not equal (==), printing both. They
// come from the site's small test header, lld_test.hpp. Wrapping the
// expected text in std::string{...} gives both sides the same type, so the
// check compares two std::string values.
//
// Sets up a course with one seat; S1 takes it and S2 must wait. Proves the
// two replies and that exactly two notifications were written, in order.
LLD_TEST(a_full_course_puts_the_next_student_on_the_waitlist) {
    Office office;
    LLD_CHECK_EQ(office.registrar.run("enroll S1 CS101"), std::string{"ok: S1 enrolled in CS101"});
    LLD_CHECK_EQ(office.registrar.run("enroll S2 CS101"),
                 std::string{"ok: S2 waitlisted for CS101 (position 1)"});
    LLD_CHECK_EQ(office.mail.str(),
                 std::string{"notify S1: you have a seat in CS101 Software Design\n"
                             "notify S2: you are number 1 on the waitlist for CS101 "
                             "Software Design\n"});
}

// S1 is seated and S2 waits; S1 drops. Proves that S2 is moved into the
// freed seat and that the waitlist is then empty, read through "report".
LLD_TEST(dropping_a_seat_moves_the_first_waiting_student_in) {
    Office office;
    office.registrar.run("enroll S1 CS101");
    office.registrar.run("enroll S2 CS101");
    LLD_CHECK_EQ(office.registrar.run("drop S1 CS101"),
                 std::string{"ok: S1 dropped CS101; S2 moved from the waitlist"});
    LLD_CHECK_EQ(office.registrar.run("report CS101"),
                 std::string{"ok: CS101 Software Design, 1/1 seats taken\n"
                             "  seated: S2 Grace Hopper\n"
                             "  waitlist: (none)"});
}

// S1 is seated, then seven bad commands are tried: a duplicate enrollment,
// an unknown student, dropping a student who holds no place, a capacity of
// 0, a capacity that is not a whole number ("2x"), a missing argument,
// and an unknown command. Each gets a "refused:" reply, and the
// final report proves CS101 is exactly as it was.
LLD_TEST(refused_commands_change_nothing) {
    Office office;
    office.registrar.run("enroll S1 CS101");
    LLD_CHECK_EQ(office.registrar.run("enroll S1 CS101"),
                 std::string{"refused: S1 is already enrolled in CS101"});
    LLD_CHECK_EQ(office.registrar.run("enroll S9 CS101"), std::string{"refused: no student S9"});
    LLD_CHECK_EQ(office.registrar.run("drop S2 CS101"),
                 std::string{"refused: S2 is not enrolled in or waiting for CS101"});
    LLD_CHECK_EQ(office.registrar.run("course CS102 0 Empty"),
                 std::string{"refused: capacity must be a whole number of at least 1"});
    LLD_CHECK_EQ(office.registrar.run("course CS102 2x Typo"),
                 std::string{"refused: capacity must be a whole number of at least 1"});
    LLD_CHECK_EQ(office.registrar.run("enroll S1"),
                 std::string{"refused: usage: enroll <student> <course>"});
    LLD_CHECK_EQ(office.registrar.run("register S1"), std::string{"refused: unknown command register"});
    LLD_CHECK_EQ(office.registrar.run("report CS101"),
                 std::string{"ok: CS101 Software Design, 1/1 seats taken\n"
                             "  seated: S1 Ada Lovelace\n"
                             "  waitlist: (none)"});
}
// [/snippet:tests]
