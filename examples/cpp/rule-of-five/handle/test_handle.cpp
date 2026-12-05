// CPP-09 tests: every connection is closed exactly once, whatever mix of
// copies, moves, and assignments happens; the Rule-of-Zero types behave the
// same way without declaring any special members.
#include "handle.hpp"
#include "roster.hpp"

#include <lld_test.hpp>

#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using lld::rule5::ConnectionHandle;
using lld::rule5::Roster;
using lld::rule5::Session;
using lld::rule5::UniqueConnection;
using lld::rule5::api::open_connections;

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) fails it if the
// condition is false, LLD_CHECK_EQ(actual, expected) fails it if the values
// differ, and LLD_CHECK_THROWS(expression, type) fails it unless the
// expression throws that exception type. Most tests work inside an inner
// block and then check that open_connections() is back to 0, which proves
// every connection was closed exactly once.

// A mix of copy, copy assignment, self-assignment, and move assignment.
LLD_TEST(copies_and_assignments_close_every_connection_once) {
    {
        ConnectionHandle a("one");
        ConnectionHandle b("two");
        ConnectionHandle c = a;  // 3 open
        // Copy and swap: a fourth connection is opened for the duplicate,
        // then b's old "two" is closed when the temporary copy dies.
        b = a;                   // closes "two", duplicates "one": still 3
        LLD_CHECK_EQ(open_connections(), 3);
        LLD_CHECK_EQ(b.address(), std::string("one"));
        // `alias` is another name for `a`, so this assigns a to itself.
        ConnectionHandle& alias = a;
        a = alias;               // self-assignment (through an alias) is safe
        LLD_CHECK_EQ(open_connections(), 3);
        c = std::move(b);        // closes c's, takes b's: 2 open
        LLD_CHECK_EQ(open_connections(), 2);
        LLD_CHECK(!b.valid());
    }
    LLD_CHECK_EQ(open_connections(), 0);
}

// The moved-from state is usable in the ways the header promises.
LLD_TEST(a_moved_from_handle_can_be_copied_and_reassigned) {
    {
        ConnectionHandle a("one");
        ConnectionHandle b = std::move(a);
        ConnectionHandle empty = a;  // copying a moved-from handle gives another empty one
        LLD_CHECK(!empty.valid());
        // Move assignment from a temporary: a closes nothing (it is null)
        // and takes over the new connection. Open now: b's and a's.
        a = ConnectionHandle("again");
        LLD_CHECK(a.valid());
        LLD_CHECK_EQ(open_connections(), 2);
    }
    LLD_CHECK_EQ(open_connections(), 0);
}

// An empty address makes connection_open return nullptr, so the
// constructor throws, and nothing was opened that would need closing.
LLD_TEST(a_failed_open_throws_and_leaks_nothing) {
    LLD_CHECK_THROWS(ConnectionHandle(""), std::runtime_error);
    LLD_CHECK_EQ(open_connections(), 0);
}

// The Rule-of-Zero types get the right operations without declaring any.
LLD_TEST(rule_of_zero_types_get_correct_special_members) {
    // static_assert is checked when the file compiles. The std::is_..._v
    // names are compile-time yes/no questions about a type: "can it be
    // moved without throwing?", "can it be copied?".
    static_assert(std::is_nothrow_move_constructible_v<ConnectionHandle>);
    static_assert(std::is_copy_constructible_v<Session>);
    static_assert(!std::is_copy_constructible_v<UniqueConnection>);
    {
        std::vector<Session> sessions;
        // The temporary Session is moved into the vector: 1 open.
        sessions.push_back(Session{"ada", ConnectionHandle("one")});
        // front() is the first element; pushing it copies the Session,
        // whose generated copy duplicates the connection: 2 open.
        sessions.push_back(sessions.front());  // copies, so duplicates
        LLD_CHECK_EQ(open_connections(), 2);
        // Moving a unique_ptr transfers the one connection: still 3, not 4.
        UniqueConnection unique = lld::rule5::open_unique("two");
        UniqueConnection taken = std::move(unique);
        LLD_CHECK_EQ(open_connections(), 3);
    }
    LLD_CHECK_EQ(open_connections(), 0);
}

// The exercise answer: the generated copy duplicates the vector, so adding
// to the copy leaves the original with its one name.
LLD_TEST(roster_copies_are_independent) {
    Roster original;
    original.add("Ada");
    Roster copy = original;
    copy.add("Grace");
    LLD_CHECK_EQ(original.size(), std::size_t{1});
    LLD_CHECK_EQ(copy.at(1), std::string("Grace"));
    Roster moved = std::move(copy);
    LLD_CHECK_EQ(moved.size(), std::size_t{2});
}
// [/snippet:tests]
