#include <optional>
#include <stdexcept>
#include <string>

#include "ask_style.hpp"
#include "getter_style.hpp"
#include "gym.hpp"
#include "lld_test.hpp"

using namespace gym;

namespace {

Gym gym_with(int capacity, Membership ana_membership) {
    Gym gym(capacity);
    gym.enrol(Member({1}, "Ana", ana_membership));
    gym.enrol(Member({2}, "Ben", Membership::unlimited_until(100)));
    return gym;
}

}  // namespace

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure if
// the condition is false. LLD_CHECK_EQ(actual, expected) does the same for
// `actual == expected`, and prints both values when they differ.
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws that
// type of exception. They come from the site's small test header,
// lld_test.hpp. The test names say what each test proves.
//
// Membership alone, with no Member or Gym: a two-visit pass allows two
// visits, then says no, and use_visit throws if asked anyway. A pass with
// zero visits cannot even be created.
LLD_TEST(a_visit_pass_uses_one_visit_per_admission_and_then_refuses) {
    Membership pass = Membership::visit_pass(2, 60);
    LLD_CHECK(pass.allows_visit(1));
    pass.use_visit(1);
    pass.use_visit(2);
    LLD_CHECK(!pass.allows_visit(3));
    LLD_CHECK_THROWS(pass.use_visit(3), std::logic_error);
    LLD_CHECK_THROWS(Membership::visit_pass(0, 60), std::invalid_argument);
}

// The boundary of the date rule: day 30 is allowed, day 31 is not.
LLD_TEST(a_membership_is_valid_on_its_last_day_but_not_after) {
    const Membership monthly = Membership::unlimited_until(30);
    LLD_CHECK(monthly.allows_visit(30));
    LLD_CHECK(!monthly.allows_visit(31));
}

// Member alone: a suspended member is refused, and the refusal used no
// visit (still 1 left) and recorded no visit day.
LLD_TEST(a_refused_admission_changes_nothing) {
    Member ben({2}, "Ben", Membership::visit_pass(1, 60));
    ben.suspend();
    LLD_CHECK(ben.admit(5) == Admission::suspended);
    const std::optional<int> left = ben.membership().visits_left();
    LLD_CHECK(left == 1);  // an optional equals 1 only if it holds 1
    LLD_CHECK(ben.visit_days().empty());
}

// Through the gym: gym_with (a helper above this snippet) builds a gym with
// the given capacity, Ana (ID 1) with the given membership, and Ben (ID 2)
// with an unlimited membership until day 100. One check-in counts one person
// inside and one visit in Ana's history.
LLD_TEST(check_in_admits_records_the_visit_and_counts_the_person_inside) {
    Gym gym = gym_with(5, Membership::unlimited_until(30));
    LLD_CHECK(gym.check_in({1}, 4) == CheckIn::admitted);
    LLD_CHECK_EQ(gym.people_inside(), 1);
    const int visits = gym.find({1})->visits_between(1, 31);
    LLD_CHECK_EQ(visits, 1);
}

// The order of the checks: with capacity 1 and Ben inside, Ana is refused
// as "full" before the member rules run, so Ana's pass keeps all 3 visits.
LLD_TEST(the_gym_checks_its_own_rules_before_asking_the_member) {
    Gym gym = gym_with(1, Membership::visit_pass(3, 60));
    LLD_CHECK(gym.check_in({2}, 4) == CheckIn::admitted);
    // Full: Ana is refused, and her pass is not touched.
    LLD_CHECK(gym.check_in({1}, 4) == CheckIn::gym_full);
    const std::optional<int> left = gym.find({1})->membership().visits_left();
    LLD_CHECK(left == 3);
    LLD_CHECK(gym.check_in({2}, 4) == CheckIn::already_inside);
}

// Leaving frees the one place, so Ana gets in. Checking out twice returns
// false the second time, because Ben is no longer inside.
LLD_TEST(check_out_frees_a_place) {
    Gym gym = gym_with(1, Membership::unlimited_until(30));
    LLD_CHECK(gym.check_in({2}, 4) == CheckIn::admitted);
    LLD_CHECK(gym.check_out({2}));
    LLD_CHECK(!gym.check_out({2}));
    LLD_CHECK(gym.check_in({1}, 4) == CheckIn::admitted);
}

// Each member-side reason reaches the desk as a CheckIn: expired, then
// (after renewing and suspending) suspended, then admitted once reinstated.
// The staff commands return false for an ID that is not enrolled.
LLD_TEST(member_rules_are_reported_through_the_gym) {
    Gym gym = gym_with(5, Membership::unlimited_until(10));
    LLD_CHECK(gym.check_in({1}, 11) == CheckIn::membership_expired);
    LLD_CHECK(gym.renew({1}, Membership::unlimited_until(40)));
    LLD_CHECK(gym.suspend({1}));
    LLD_CHECK(gym.check_in({1}, 11) == CheckIn::suspended);
    LLD_CHECK(gym.reinstate({1}));
    LLD_CHECK(gym.check_in({1}, 11) == CheckIn::admitted);
    LLD_CHECK(gym.check_in({7}, 11) == CheckIn::unknown_member);
    LLD_CHECK(!gym.suspend({7}));
}

// A second enrol with the same ID is refused and does not replace Ana.
// Gym(0) throws, so a gym with no room cannot exist.
LLD_TEST(an_id_can_be_enrolled_only_once) {
    Gym gym(3);
    LLD_CHECK(gym.enrol(Member({1}, "Ana", Membership::unlimited_until(30))));
    LLD_CHECK(!gym.enrol(Member({1}, "Someone else", Membership::unlimited_until(90))));
    LLD_CHECK_EQ(gym.find({1})->name(), std::string("Ana"));
    LLD_CHECK_THROWS(Gym(0), std::invalid_argument);
}

LLD_TEST(the_flawed_version_gives_the_same_answers) {
    // The problem with ask_style::Gym is not that it is wrong today.
    // Same scenario as the next test: capacity 1, Ana unlimited (-1) until
    // day 30, Ben a one-visit pass until day 60.
    ask_style::Gym flawed(1);
    flawed.enrol(1, "Ana", 30, -1);
    flawed.enrol(2, "Ben", 60, 1);
    LLD_CHECK_EQ(flawed.check_in(2, 5), std::string("admitted"));
    LLD_CHECK_EQ(flawed.check_in(1, 5), std::string("gym full"));
    flawed.check_out(2);
    LLD_CHECK_EQ(flawed.check_in(2, 6), std::string("no visits left"));
    LLD_CHECK_EQ(flawed.check_in(1, 31), std::string("membership expired"));
}

// The getter version gives the same answers too: its flaw, like the first
// one's, is in what it costs to change, which a test cannot show.
LLD_TEST(the_getter_version_gives_the_same_answers) {
    getter_style::Gym better(1);
    better.enrol(getter_style::Member({1}, "Ana", 30, std::nullopt));
    better.enrol(getter_style::Member({2}, "Ben", 60, 1));
    LLD_CHECK(better.check_in({2}, 5) == CheckIn::admitted);
    LLD_CHECK(better.check_in({1}, 5) == CheckIn::gym_full);
    better.check_out({2});
    LLD_CHECK(better.check_in({2}, 6) == CheckIn::no_visits_left);
    LLD_CHECK(better.check_in({1}, 31) == CheckIn::membership_expired);
}
// [/snippet:tests]
