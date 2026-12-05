#include <stdexcept>
#include <string>
#include <vector>

#include "enrollment.hpp"
#include "fixture.hpp"
#include "lld_test.hpp"
#include "sync_dispatcher.hpp"

// [snippet:sync-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, LLD_CHECK_EQ(actual, expected) if the two
// values differ, and LLD_CHECK_THROWS(expression, type) unless the
// expression throws that type. They come from the site's small test
// header, lld_test.hpp. Components (from tests/fixture.hpp) is the
// program's billing (fee 100), notifier and subscriptions, wired as in
// main; student("S1") and course(1) make an id and a one-seat CS101.

// One handler, for StudentSeated only, records the ids it sees. The
// waitlist event matches no subscription; the seat event is handled
// before publish returns, so `seen` can be checked straight after.
LLD_TEST(a_handler_runs_before_publish_returns_and_only_for_its_type) {
    events::Subscribers subscribers;
    std::vector<std::string> seen;
    subscribers.on<domain::StudentSeated>("seats", [&seen](const auto& event, events::Publisher&) {
        seen.push_back(event.student.text());
    });
    events::SyncDispatcher dispatcher{subscribers};

    dispatcher.publish(domain::StudentWaitlisted{student("S2"), cs101(), 1});
    dispatcher.publish(domain::StudentSeated{student("S1"), cs101()});
    LLD_CHECK_EQ(seen.size(), std::size_t{1});
    LLD_CHECK_EQ(seen[0], std::string{"S1"});
}

// The surprise of synchronous dispatch: billing handles the seat first and
// publishes FeeCharged, whose notifier handler runs at once, inside
// billing's call. So the charge notice is sent before the seat notice.
LLD_TEST(an_event_published_by_a_handler_jumps_ahead_of_later_handlers) {
    Components components;  // billing is subscribed before the notifier
    components.notifier.add_address(student("S1"));
    events::SyncDispatcher dispatcher{components.subscribers};
    app::Enrollment enrollment{course(1), dispatcher};

    enrollment.enroll(student("S1"));
    const std::vector<std::string>& sent = components.notifier.sent();
    LLD_CHECK_EQ(sent.size(), std::size_t{2});
    LLD_CHECK_EQ(sent[0], std::string{"to S1: you were charged 100 for CS101"});  // too early
    LLD_CHECK_EQ(sent[1], std::string{"to S1: you have a seat in CS101"});
}

// No address for S1: billing charges, then the notifier's FeeCharged
// handler throws. The exception comes out of enroll, but the seat and the
// charge are already made, and no message was sent.
LLD_TEST(a_throwing_handler_reaches_the_caller_after_the_change_is_kept) {
    Components components;  // S1 has no address, so the notifier throws
    events::SyncDispatcher dispatcher{components.subscribers};
    app::Enrollment enrollment{course(1), dispatcher};

    LLD_CHECK_THROWS(enrollment.enroll(student("S1")), std::runtime_error);
    LLD_CHECK(enrollment.course().contains(student("S1")));            // the change was kept
    LLD_CHECK_EQ(components.billing.charges().size(), std::size_t{1});  // billing ran first
    LLD_CHECK(components.notifier.sent().empty());
}
// [/snippet:sync-tests]
