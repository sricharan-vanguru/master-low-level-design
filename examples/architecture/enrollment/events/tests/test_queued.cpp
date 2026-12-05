#include <string>
#include <vector>

#include "enrollment.hpp"
#include "fixture.hpp"
#include "lld_test.hpp"
#include "queued_dispatcher.hpp"

// [snippet:queued-tests]
// Components (from tests/fixture.hpp) is billing (fee 100), the notifier
// and the subscriptions, wired as in main; student("S1") and course(1)
// make an id and a one-seat CS101. LLD_CHECK_EQ(actual, expected) records
// a failure if the two values differ.

// The use case returns its reply while the event is still queued: no
// handler has run until run() is called.
LLD_TEST(publish_only_queues_until_run) {
    Components components;
    components.notifier.add_address(student("S1"));
    events::QueuedDispatcher dispatcher{components.subscribers};
    app::Enrollment enrollment{course(1), dispatcher};

    LLD_CHECK_EQ(enrollment.enroll(student("S1")), std::string{"ok: S1 has a seat in CS101"});
    LLD_CHECK_EQ(dispatcher.pending(), std::size_t{1});
    LLD_CHECK(components.billing.charges().empty());  // nothing has reacted yet
    dispatcher.run();
    LLD_CHECK_EQ(dispatcher.pending(), std::size_t{0});
    LLD_CHECK_EQ(components.billing.charges().size(), std::size_t{1});
}

// The opposite of the synchronous order: billing's FeeCharged goes to the
// back of the queue, so the seat notice (handled with #1) comes first.
LLD_TEST(an_event_published_by_a_handler_waits_its_turn) {
    Components components;
    components.notifier.add_address(student("S1"));
    events::QueuedDispatcher dispatcher{components.subscribers};
    app::Enrollment enrollment{course(1), dispatcher};

    enrollment.enroll(student("S1"));
    dispatcher.run();
    const std::vector<std::string>& sent = components.notifier.sent();
    LLD_CHECK_EQ(sent.size(), std::size_t{2});
    LLD_CHECK_EQ(sent[0], std::string{"to S1: you have a seat in CS101"});
    LLD_CHECK_EQ(sent[1], std::string{"to S1: you were charged 100 for CS101"});
}

// No address for S1: both notifier calls (the seat, then the charge)
// fail and are recorded, while billing still charges. Nothing throws.
LLD_TEST(a_failing_handler_is_recorded_and_the_others_still_run) {
    Components components;  // S1 has no address
    events::QueuedDispatcher dispatcher{components.subscribers};
    app::Enrollment enrollment{course(1), dispatcher};

    enrollment.enroll(student("S1"));
    dispatcher.run();
    LLD_CHECK_EQ(components.billing.charges().size(), std::size_t{1});
    LLD_CHECK_EQ(dispatcher.failures().size(), std::size_t{2});  // the seat and the charge notices
    LLD_CHECK_EQ(dispatcher.failures()[0].handler, std::string{"notifier"});
    LLD_CHECK_EQ(dispatcher.failures()[0].reason, std::string{"no mail address for S1"});
}

// S1 has an address and S2 does not. The trace has one line per event:
// #1 and #2 from the use cases, then #3, published by billing while #1
// was handled, so it is marked "(from #1)".
LLD_TEST(the_trace_names_each_event_its_cause_and_its_handlers) {
    Components components;
    components.notifier.add_address(student("S1"));
    events::QueuedDispatcher dispatcher{components.subscribers};
    app::Enrollment enrollment{course(1), dispatcher};

    enrollment.enroll(student("S1"));
    enrollment.enroll(student("S2"));
    dispatcher.run();
    const std::vector<std::string>& trace = dispatcher.trace();
    LLD_CHECK_EQ(trace.size(), std::size_t{3});
    LLD_CHECK_EQ(trace[0], std::string{"#1 S1 seated in CS101: billing, notifier"});
    LLD_CHECK_EQ(trace[1], std::string{"#2 S2 waiting for CS101, position 1: notifier FAILED"});
    LLD_CHECK_EQ(trace[2], std::string{"#3 S1 charged 100 for CS101 (from #1): notifier"});
}
// [/snippet:queued-tests]

// [snippet:exercise-answer]
// Two failures (the seat and charge notices for S1) are retried after the
// address is added. Only the notifier runs again, in the original order,
// and billing's one charge stays one.
LLD_TEST(a_retry_runs_only_the_failed_handler) {
    Components components;  // S1 has no address yet
    events::QueuedDispatcher dispatcher{components.subscribers};
    app::Enrollment enrollment{course(1), dispatcher};
    enrollment.enroll(student("S1"));
    dispatcher.run();

    components.notifier.add_address(student("S1"));
    dispatcher.retry_failures(3);
    LLD_CHECK(dispatcher.failures().empty());
    LLD_CHECK_EQ(components.billing.charges().size(), std::size_t{1});  // not charged twice
    const std::vector<std::string>& sent = components.notifier.sent();
    LLD_CHECK_EQ(sent.size(), std::size_t{2});
    LLD_CHECK_EQ(sent[0], std::string{"to S1: you have a seat in CS101"});  // still in order
    LLD_CHECK_EQ(sent[1], std::string{"to S1: you were charged 100 for CS101"});
}

// With a limit of 2: the first retry fails again and raises attempts from
// 1 to 2; the second retry finds attempts at the limit and moves both
// failures to given_up() without calling the handler.
LLD_TEST(a_failure_is_kept_with_its_attempts_until_the_limit) {
    Components components;
    events::QueuedDispatcher dispatcher{components.subscribers};
    app::Enrollment enrollment{course(1), dispatcher};
    enrollment.enroll(student("S1"));
    dispatcher.run();

    dispatcher.retry_failures(2);  // still no address
    LLD_CHECK_EQ(dispatcher.failures().size(), std::size_t{2});
    LLD_CHECK_EQ(dispatcher.failures()[0].attempts, 2);
    dispatcher.retry_failures(2);  // the limit is reached: not tried again
    LLD_CHECK(dispatcher.failures().empty());
    LLD_CHECK_EQ(dispatcher.given_up().size(), std::size_t{2});
    LLD_CHECK_EQ(dispatcher.given_up()[0].reason, std::string{"no mail address for S1"});
    LLD_CHECK_EQ(components.billing.charges().size(), std::size_t{1});
}

// `throw 42` throws an int, not a std::exception; catch (...) still
// records it, with reason_for's fixed text.
LLD_TEST(a_handler_that_throws_anything_is_still_recorded) {
    events::Subscribers subscribers;
    subscribers.on<domain::StudentSeated>("odd", [](const auto&, events::Publisher&) { throw 42; });
    events::QueuedDispatcher dispatcher{subscribers};
    dispatcher.publish(domain::StudentSeated{student("S1"), cs101()});
    dispatcher.run();
    LLD_CHECK_EQ(dispatcher.failures().size(), std::size_t{1});
    LLD_CHECK_EQ(dispatcher.failures()[0].reason,
                 std::string{"an exception not derived from std::exception"});
}
// [/snippet:exercise-answer]
