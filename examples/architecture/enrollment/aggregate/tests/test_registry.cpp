#include <sstream>
#include <string>

#include "lld_test.hpp"
#include "registry.hpp"

// [snippet:registry-tests]
// LLD_TEST and LLD_CHECK_EQ come from lld_test.hpp, as in the course tests.
// These tests drive the application layer through its text interface,
// with a std::ostringstream (a stream that writes into a string) in place
// of std::cout, so the notifications can be read back with out.str().

// Setup: CS101 with one seat, students S1 and S2. Proves: a kept
// enrollment publishes one line; a refused second enrollment returns the
// refusal and adds nothing to the stream.
LLD_TEST(events_are_published_only_for_kept_changes) {
    std::ostringstream out;
    app::Registry registry{out};
    registry.add_course("CS101", 1, "Software Design");
    registry.add_student("S1");
    registry.add_student("S2");

    LLD_CHECK_EQ(registry.enroll("S1", "CS101"), std::string{"ok: S1 enrolled in CS101"});
    LLD_CHECK_EQ(out.str(), std::string{"notify S1: you have a seat in CS101\n"});
    LLD_CHECK_EQ(registry.enroll("S1", "CS101"), std::string{"refused: S1 is already in CS101"});
    LLD_CHECK_EQ(out.str(), std::string{"notify S1: you have a seat in CS101\n"});  // nothing new
}

// Proves: text that does not parse is refused with a reply, not an
// exception, and nothing is added.
LLD_TEST(a_malformed_id_is_refused_at_the_edge) {
    std::ostringstream out;
    app::Registry registry{out};
    LLD_CHECK_EQ(registry.add_course("cs-1", 10, "Bad Code"),
                 std::string{"refused: cs-1 is not a course code"});
    LLD_CHECK_EQ(registry.add_student("student1"), std::string{"refused: student1 is not a student id"});
}
// [/snippet:registry-tests]
