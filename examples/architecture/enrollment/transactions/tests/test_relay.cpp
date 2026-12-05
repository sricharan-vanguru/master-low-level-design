#include "enrollment_app.hpp"
#include "lld_test.hpp"

namespace {

domain::StudentId student(const char* text) { return *domain::StudentId::parse(text); }
domain::CourseCode code(const char* text) { return *domain::CourseCode::parse(text); }

struct World {
    store::Store<app::EnrollmentTables> enrollment;
    store::Store<billing::BillingTables> billing;
    app::Registrar registrar{enrollment, 100};
    app::BillingRelay relay{enrollment, billing};

    World() {
        registrar.add_course(code("CS101"), "Software Design", 30);
        registrar.add_student(student("S1"));
        registrar.enroll(student("S1"), code("CS101"));  // one charge message
    }
    int owed() const { return billing.committed().accounts.at(student("S1")).owed(); }
};

}  // namespace

// [snippet:relay-tests]
// Each test makes a fresh World (defined above the snippet): the two
// stores, a registrar, a relay, and S1 already seated in CS101, so one
// charge message for 100 is waiting. owed() reads S1's committed account.

// A failure between the two transactions: billing has charged, but the
// message is not removed. The second deliver sends it again; the account
// ignores the repeat, and only then is the message removed.
LLD_TEST(a_message_delivered_twice_is_charged_once) {
    World world;
    world.enrollment.fail_next_commit();  // the charge commits, removing the message fails
    LLD_CHECK_THROWS(world.relay.deliver(), store::Refused);
    LLD_CHECK_EQ(world.owed(), 100);
    LLD_CHECK_EQ(world.enrollment.committed().outbox.size(), std::size_t{1});
    LLD_CHECK_EQ(world.relay.deliver(), 1);  // delivered again
    LLD_CHECK_EQ(world.owed(), 100);
    LLD_CHECK(world.enrollment.committed().outbox.empty());
}

// A failure in the first transaction: billing keeps nothing (not even a
// new, empty account), and deliver stops before the removal, so the
// message waits and the next deliver charges it.
LLD_TEST(a_failed_charge_leaves_the_message_waiting) {
    World world;
    world.billing.fail_next_commit();
    LLD_CHECK_THROWS(world.relay.deliver(), store::Refused);
    LLD_CHECK(world.billing.committed().accounts.empty());
    LLD_CHECK_EQ(world.enrollment.committed().outbox.size(), std::size_t{1});
    LLD_CHECK_EQ(world.relay.deliver(), 1);
    LLD_CHECK_EQ(world.owed(), 100);
}
// [/snippet:relay-tests]
