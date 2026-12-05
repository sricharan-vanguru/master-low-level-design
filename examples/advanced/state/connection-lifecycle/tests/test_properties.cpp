#include "connection.hpp"

#include <lld_test.hpp>

#include <cstdint>
#include <random>
#include <variant>

using namespace conn;

namespace {

// Makes a random event. Attempts are small so that they often match;
// every successful dial gets a new session, as a real network would.
Event random_event(std::mt19937& random, std::uint64_t& last_session) {
    const auto pick = [&random](int low, int high) {
        return std::uniform_int_distribution<int>(low, high)(random);
    };
    switch (pick(0, 5)) {
        case 0:
            return ConnectRequested{};
        case 1:
            return DialSucceeded{pick(1, 3), SessionId{++last_session}};
        case 2:
            return DialFailed{pick(1, 3), "refused"};
        case 3:
            return ConnectionLost{SessionId{static_cast<std::uint64_t>(pick(0, 3)) + last_session - 3}};
        case 4:
            return RetryTimerFired{pick(1, 3)};
        default:
            return CloseRequested{};
    }
}

}  // namespace

// [snippet:random-walk]
// Instead of chosen cases, this test plays 200 runs of 50 random events
// each, starting from Idle every run, and after every step checks four
// rules that must hold whatever happened before. random_event (above,
// not shown) picks one of the six events, with attempts from 1 to 3, a
// new session for each success, and a loss for one of the last four
// sessions.
LLD_TEST(random_event_sequences_keep_the_rules) {
    // std::mt19937 is a standard pseudo-random number generator. Starting
    // it from the same number (the seed) gives the same sequence each time.
    std::mt19937 random(2026);  // a fixed seed, so a failure can be repeated
    const RetryPolicy policy;
    std::uint64_t last_session = 3;  // random_event adds 1 for each new session
    for (int run = 0; run < 200; ++run) {
        State state = Idle{};
        for (int i = 0; i < 50; ++i) {
            const Event event = random_event(random, last_session);
            const Step step = transition(state, event, policy);
            // The rules below look at the state before (state), the event,
            // and the step's result; the step is applied at the loop's end.

            // Nothing leaves Closed.
            if (std::holds_alternative<Closed>(state)) {
                LLD_CHECK(std::holds_alternative<Closed>(step.next));
            }
            // An attempt number stays within the policy.
            // std::get_if<Connecting>(&v) returns a pointer to the Connecting
            // inside v if v holds one, or nullptr if it holds anything else.
            // Declaring it inside `if (...)` runs the body only when it is
            // not null, so `dialing->attempt` is always safe here.
            if (const auto* dialing = std::get_if<Connecting>(&step.next)) {
                LLD_CHECK(dialing->attempt >= 1 && dialing->attempt <= policy.max_attempts);
            }
            // Only a change changes the state.
            if (step.verdict != Verdict::changed) {
                LLD_CHECK(step.next == state);
            }
            // Every session that opens is either used or hung up, never leaked.
            if (const auto* opened = std::get_if<DialSucceeded>(&event)) {
                const bool used = step.next == State(Connected{opened->session});
                const bool hung_up = step.command == Command(HangUp{opened->session});
                // != between two bools means "exactly one of them is true":
                // not neither (a leak), and not both (connected, yet hung up).
                LLD_CHECK(used != hung_up);
            }
            state = step.next;  // apply the step and go on to the next event
        }
    }
}
// [/snippet:random-walk]
