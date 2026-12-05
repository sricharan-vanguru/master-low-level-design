#include <string>

#include "enrollment_app.hpp"
#include "lld_test.hpp"

namespace {

domain::StudentId student(const char* text) { return *domain::StudentId::parse(text); }
domain::CourseCode code(const char* text) { return *domain::CourseCode::parse(text); }

struct World {
    store::Store<app::EnrollmentTables> store;
    app::Registrar registrar{store, 100};

    World() {
        registrar.add_course(code("CS101"), "Software Design", 1);
        for (const char* id : {"S1", "S2"}) registrar.add_student(student(id));
    }
    const app::EnrollmentTables& tables() const { return store.committed(); }
};

}  // namespace

// [snippet:registrar-tests]
// Each test makes a fresh World (defined above the snippet): an enrollment
// store, a registrar with a fee of 100, course CS101 with one seat, and
// students S1 and S2. world.tables() is the store's committed tables, so
// every check reads only what a commit kept.

// One seat taken: the course, the load and the outbox all changed.
LLD_TEST(an_enrollment_and_its_charge_message_commit_together) {
    World world;
    LLD_CHECK_EQ(world.registrar.enroll(student("S1"), code("CS101")), std::string{"seated"});
    LLD_CHECK(world.tables().courses.at(code("CS101")).contains(student("S1")));
    LLD_CHECK_EQ(world.tables().loads.at(student("S1")).courses().size(), std::size_t{1});
    LLD_CHECK_EQ(world.tables().outbox.size(), std::size_t{1});
    LLD_CHECK_EQ(world.tables().outbox.front().amount, 100);
}

// The commit is forced to fail: the exception reaches the test, and none of
// the three tables shows any trace of the enrollment.
LLD_TEST(a_failed_commit_keeps_none_of_the_three_changes) {
    World world;
    world.store.fail_next_commit();
    LLD_CHECK_THROWS(world.registrar.enroll(student("S1"), code("CS101")), store::Refused);
    LLD_CHECK(!world.tables().courses.at(code("CS101")).contains(student("S1")));
    LLD_CHECK(world.tables().loads.at(student("S1")).courses().empty());
    LLD_CHECK(world.tables().outbox.empty());
}

// A refusal is a reply, not an exception, and it does not commit: the
// store's commit count is the same after two refusals.
LLD_TEST(a_refusal_commits_nothing) {
    World world;
    world.registrar.enroll(student("S1"), code("CS101"));
    const int commits = world.store.commits();
    LLD_CHECK_EQ(world.registrar.enroll(student("S1"), code("CS101")), std::string{"already_in_course"});
    LLD_CHECK_EQ(world.registrar.enroll(student("S9"), code("CS101")), std::string{"no_such_student"});
    LLD_CHECK_EQ(world.store.commits(), commits);
}

// The charge follows the seat: S2 waits with no message, and S1's drop
// promotes S2 and queues S2's message in the same transaction.
LLD_TEST(a_waitlisted_student_is_charged_when_promoted) {
    World world;
    world.registrar.enroll(student("S1"), code("CS101"));
    world.registrar.enroll(student("S2"), code("CS101"));  // waitlisted: no charge yet
    LLD_CHECK_EQ(world.tables().outbox.size(), std::size_t{1});
    LLD_CHECK_EQ(world.registrar.drop(student("S1"), code("CS101")), std::string{"left_seat"});
    LLD_CHECK_EQ(world.tables().outbox.size(), std::size_t{2});
    LLD_CHECK(world.tables().outbox.back().student == student("S2"));
}
// [/snippet:registrar-tests]
