#include "connection.hpp"

#include <lld_test.hpp>

#include <array>
#include <chrono>
#include <cstddef>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

using namespace conn;
using namespace std::chrono_literals;

namespace {

// [snippet:names]
// The index of each alternative, by name, checked against the variants.
// A variant numbers its alternatives from 0 in the order they are listed,
// and index() returns that number. The tests compare these numbers, so
// st::waiting reads better than a bare 3. Each small namespace (st, ev,
// cmd) keeps names such as `close` from clashing.
namespace st {
constexpr std::size_t idle = 0, connecting = 1, connected = 2, waiting = 3, closed = 4;
}
namespace ev {
constexpr std::size_t connect = 0, succeeded = 1, failed = 2, lost = 3, timer = 4, close = 5;
}
namespace cmd {
constexpr std::size_t dial = 0, start_timer = 1, cancel_dial = 2, hang_up = 3;
}
// static_assert is checked by the compiler: the build fails if it is
// false. std::variant_alternative_t<3, State> is "the type at index 3 of
// State", and std::is_same_v asks whether two types are the same. So if
// someone reorders a variant, these names stop compiling instead of
// silently pointing at the wrong alternative.
static_assert(std::is_same_v<std::variant_alternative_t<st::waiting, State>, WaitingToRetry>);
static_assert(std::is_same_v<std::variant_alternative_t<st::closed, State>, Closed>);
static_assert(std::is_same_v<std::variant_alternative_t<ev::timer, Event>, RetryTimerFired>);
static_assert(std::is_same_v<std::variant_alternative_t<ev::close, Event>, CloseRequested>);
static_assert(std::is_same_v<std::variant_alternative_t<cmd::hang_up, Command>, HangUp>);
// [/snippet:names]

// [snippet:samples]
// One sample of each state and each event, in variant order. The events
// carry the samples' attempt (2) and session (5), so each cell shows its
// main behavior; late events have their own tests.
// std::variant_size_v<State> is the number of alternatives (5 states, 6
// events), so the arrays have exactly one slot per alternative. Slot i
// must hold alternative i; the first test below checks that.
const std::array<State, std::variant_size_v<State>> states = {
    Idle{}, Connecting{2}, Connected{SessionId{5}}, WaitingToRetry{2, 200ms}, Closed{},
};
const std::array<Event, std::variant_size_v<Event>> events = {
    ConnectRequested{},           DialSucceeded{2, SessionId{9}}, DialFailed{2, "refused"},
    ConnectionLost{SessionId{5}}, RetryTimerFired{2},             CloseRequested{},
};
// [/snippet:samples]

// [snippet:table]
// The specification, copied from the state diagram: for each state and
// event, the state that follows, the verdict, and the command.
// States, events, and commands are written as indexes (st::, ev::, cmd::),
// which says which KIND of state or command is expected, not its data.
struct Row {
    std::size_t state;                   // the sample state to start from
    std::size_t event;                   // the sample event to apply
    std::size_t next;                    // the kind of state expected after it
    Verdict verdict;                     // changed, same, or rejected
    std::optional<std::size_t> command;  // the kind of command, or none
};

// Short names so that each row of the table fits on one line.
constexpr auto changed = Verdict::changed;
constexpr auto same = Verdict::unchanged;
constexpr auto rejected = Verdict::rejected;
constexpr auto none = std::nullopt;

// 30 rows: 5 states times 6 events. Read the first one as "Idle plus
// connect requested gives Connecting, changed, with a Dial command".
const std::vector<Row> table = {
    {st::idle, ev::connect, st::connecting, changed, cmd::dial},
    {st::idle, ev::succeeded, st::idle, same, cmd::hang_up},
    {st::idle, ev::failed, st::idle, same, none},
    {st::idle, ev::lost, st::idle, same, none},
    {st::idle, ev::timer, st::idle, same, none},
    {st::idle, ev::close, st::closed, changed, none},

    {st::connecting, ev::connect, st::connecting, same, none},
    {st::connecting, ev::succeeded, st::connected, changed, none},
    {st::connecting, ev::failed, st::waiting, changed, cmd::start_timer},
    {st::connecting, ev::lost, st::connecting, same, none},
    {st::connecting, ev::timer, st::connecting, same, none},
    {st::connecting, ev::close, st::closed, changed, cmd::cancel_dial},

    {st::connected, ev::connect, st::connected, same, none},
    {st::connected, ev::succeeded, st::connected, same, cmd::hang_up},
    {st::connected, ev::failed, st::connected, same, none},
    {st::connected, ev::lost, st::connecting, changed, cmd::dial},
    {st::connected, ev::timer, st::connected, same, none},
    {st::connected, ev::close, st::closed, changed, cmd::hang_up},

    {st::waiting, ev::connect, st::waiting, same, none},
    {st::waiting, ev::succeeded, st::waiting, same, cmd::hang_up},
    {st::waiting, ev::failed, st::waiting, same, none},
    {st::waiting, ev::lost, st::waiting, same, none},
    {st::waiting, ev::timer, st::connecting, changed, cmd::dial},
    {st::waiting, ev::close, st::closed, changed, none},

    {st::closed, ev::connect, st::closed, rejected, none},
    {st::closed, ev::succeeded, st::closed, same, cmd::hang_up},
    {st::closed, ev::failed, st::closed, same, none},
    {st::closed, ev::lost, st::closed, same, none},
    {st::closed, ev::timer, st::closed, same, none},
    {st::closed, ev::close, st::closed, same, none},
};
// [/snippet:table]

std::string name(const Row& row) {
    return "state " + std::to_string(row.state) + ", event " + std::to_string(row.event);
}

}  // namespace

// [snippet:exhaustive-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_EQ(actual, expected) records a
// failure, printing both values, if they are not equal. They come from
// the site's small test header, lld_test.hpp.

// Proves the table is complete: every (state, event) pair appears exactly
// once, and the samples sit in variant order.
LLD_TEST(the_table_has_one_row_for_every_state_and_event) {
    // A std::set keeps each value once, so a pair written twice is
    // counted once.
    std::set<std::pair<std::size_t, std::size_t>> cells;
    for (const Row& row : table) {
        LLD_CHECK(row.state < states.size() && row.event < events.size());
        cells.insert({row.state, row.event});
    }
    LLD_CHECK_EQ(table.size(), states.size() * events.size());
    // 30 rows and 30 different pairs: no pair twice, and since there are
    // only 30 possible pairs, none is missing either.
    LLD_CHECK_EQ(cells.size(), table.size());  // no pair twice, so none missing
    // Sample i really is alternative i, so the indexes in the rows mean what
    // the names say.
    for (std::size_t i = 0; i < states.size(); ++i) {
        LLD_CHECK_EQ(states[i].index(), i);
    }
    for (std::size_t i = 0; i < events.size(); ++i) {
        LLD_CHECK_EQ(events[i].index(), i);
    }
}

// Proves the code agrees with the table: runs transition on each row's
// sample state and event, and compares the kind of the result with the row.
LLD_TEST(every_state_and_event_behaves_as_the_table_says) {
    const RetryPolicy policy;
    std::string first_mismatch;  // stays empty while everything matches
    for (const Row& row : table) {
        const Step step = transition(states[row.state], events[row.event], policy);
        // Reduce the command to its index, or nothing, to match Row::command.
        // step.command->index() reads index() of the Command inside the
        // optional; `?:` picks that or std::nullopt.
        const std::optional<std::size_t> command =
            step.command ? std::optional(step.command->index()) : std::nullopt;
        const bool matches =
            step.next.index() == row.next && step.verdict == row.verdict && command == row.command;
        if (!matches && first_mismatch.empty()) {
            first_mismatch = name(row);  // keep only the first, such as "state 4, event 5"
        }
    }
    // Comparing with an empty string makes a failure print the bad cell.
    LLD_CHECK_EQ(first_mismatch, std::string());
}
// [/snippet:exhaustive-tests]

// [snippet:detail-tests]
// The table above checks only the kind of each result. This test follows
// one retry story and checks the data too: attempt numbers, the delay, the
// saved reason, and the session that is hung up. State(...) and Command(...)
// wrap one struct in the variant so it can be compared with ==.
LLD_TEST(the_data_carried_from_state_to_state_is_right) {
    const RetryPolicy policy;  // 3 attempts, 100 ms doubling to at most 2000 ms

    // Attempt 2 fails: wait 200 ms (100 ms doubled once) before attempt 3.
    Step step = transition(Connecting{2}, DialFailed{2, "refused"}, policy);
    LLD_CHECK(step.next == State(WaitingToRetry{2, 200ms}));
    LLD_CHECK(step.command == Command(StartRetryTimer{2, 200ms}));

    // The timer for attempt 2 fires: dial attempt 3.
    step = transition(WaitingToRetry{2, 200ms}, RetryTimerFired{2}, policy);
    LLD_CHECK(step.next == State(Connecting{3}));
    LLD_CHECK(step.command == Command(Dial{3}));

    step = transition(Connecting{3}, DialFailed{3, "refused"}, policy);  // the last attempt
    LLD_CHECK(step.next == State(Idle{"refused"}));  // gave up, and kept the reason
    LLD_CHECK(!step.command);  // no timer, no dial: nothing for the caller to do

    step = transition(Connected{SessionId{5}}, CloseRequested{}, policy);
    LLD_CHECK(step.command == Command(HangUp{SessionId{5}}));
}

// Every event here belongs to an older attempt or session than the state
// expects (the samples in the table never do). Each must leave the state
// alone, and the late success must still be hung up.
LLD_TEST(late_replies_and_timers_are_ignored_or_cleaned_up) {
    const RetryPolicy policy;
    const State dialing_2 = Connecting{2};
    // A failure for attempt 1 while attempt 2 is in progress: ignored.
    Step step = transition(dialing_2, DialFailed{1, "timeout"}, policy);
    LLD_CHECK(step.next == dialing_2 && step.verdict == Verdict::unchanged && !step.command);

    // A success for attempt 1: the state stays, but session 8 is hung up.
    step = transition(dialing_2, DialSucceeded{1, SessionId{8}}, policy);
    LLD_CHECK(step.next == dialing_2);
    LLD_CHECK(step.command == Command(HangUp{SessionId{8}}));

    // Session 4 lost while connected on session 5: not ours, ignored.
    step = transition(Connected{SessionId{5}}, ConnectionLost{SessionId{4}}, policy);
    LLD_CHECK(step.next == State(Connected{SessionId{5}}) && step.verdict == Verdict::unchanged);

    // The timer for attempt 1 while waiting after attempt 2: ignored.
    step = transition(WaitingToRetry{2, 200ms}, RetryTimerFired{1}, policy);
    LLD_CHECK(step.next == State(WaitingToRetry{2, 200ms}) && !step.command);
}
// [/snippet:detail-tests]

LLD_TEST(retry_delays_double_up_to_the_cap) {
    const RetryPolicy policy;
    LLD_CHECK_EQ(policy.delay_after(1).count(), 100);
    LLD_CHECK_EQ(policy.delay_after(2).count(), 200);
    LLD_CHECK_EQ(policy.delay_after(5).count(), 1'600);
    LLD_CHECK_EQ(policy.delay_after(6).count(), 2'000);
    LLD_CHECK_EQ(policy.delay_after(1'000).count(), 2'000);  // stops doubling at the cap
}

// [snippet:connection-tests]
// A compile-time check that moving one State into another cannot throw.
// Connection::handle relies on it: its last step must not fail half way.
static_assert(std::is_nothrow_move_assignable_v<State>);

// Proves the strong guarantee for a rejected event. LLD_CHECK_THROWS(
// expression, type) fails unless the expression throws that type.
LLD_TEST(a_rejected_event_throws_and_changes_nothing) {
    Connection connection{RetryPolicy{}};
    // Close from Idle: allowed, and there is nothing to clean up.
    LLD_CHECK(connection.handle(CloseRequested{}) == std::nullopt);
    // Connect after close is rejected, so handle throws ...
    LLD_CHECK_THROWS(connection.handle(ConnectRequested{}), std::logic_error);
    // ... and the state is still Closed afterwards.
    LLD_CHECK(connection.state() == State(Closed{}));
}
// [/snippet:connection-tests]
