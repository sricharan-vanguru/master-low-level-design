#include "connection.hpp"

#include <stdexcept>
#include <utility>

namespace conn {

std::chrono::milliseconds RetryPolicy::delay_after(int failed_attempt) const {
    std::chrono::milliseconds delay = first_delay;
    for (int i = 1; i < failed_attempt && delay < max_delay; ++i) {
        delay *= 2;
    }
    return delay < max_delay ? delay : max_delay;
}

namespace {

Step unchanged(const State& state, std::optional<Command> command = std::nullopt) {
    return Step{state, std::move(command), Verdict::unchanged};
}

Step changed(State next, std::optional<Command> command = std::nullopt) {
    return Step{std::move(next), std::move(command), Verdict::changed};
}

// [snippet:handlers]
// One function for each cell of the table that does something. Overload
// resolution picks the most specific one for each state and event.
//
// Every `on` takes (the current state, the event, the retry policy) and
// returns a Step. A parameter with a type but no name, such as
// `const Idle&`, is one the function does not need to read: the type
// alone is what selects the overload. Two small helpers, defined just
// above, build the Step: changed(next, command) for a real change, and
// unchanged(state, command) to stay put. The command is optional in both,
// and leaving it out means "no command". Passing a Dial or a Connecting
// where a Command or a State is expected wraps it in the variant.

// Idle + connect: start the first attempt, and ask for its dial.
Step on(const Idle&, const ConnectRequested&, const RetryPolicy&) {
    return changed(Connecting{1}, Dial{1});
}

// Connecting + a success: connected, but only if the reply is for the
// attempt in progress. A reply for another attempt is late; its session
// is real, though, so it is hung up instead of being forgotten.
Step on(const Connecting& now, const DialSucceeded& event, const RetryPolicy&) {
    if (event.attempt != now.attempt) {
        return unchanged(now, HangUp{event.session});  // a late reply: do not leak it
    }
    return changed(Connected{event.session});
}

// Connecting + a failure for the attempt in progress: give up after the
// last attempt, otherwise wait and retry. A failure for another attempt
// is late and changes nothing.
Step on(const Connecting& now, const DialFailed& event, const RetryPolicy& policy) {
    if (event.attempt != now.attempt) {
        return unchanged(now);  // late: ignore it
    }
    if (now.attempt >= policy.max_attempts) {
        return changed(Idle{event.reason});  // give up, and say why
    }
    // Not the last attempt: work out the wait (100 ms after attempt 1 with
    // the defaults), remember it in the new state, and ask for a timer.
    const auto delay = policy.delay_after(now.attempt);
    return changed(WaitingToRetry{now.attempt, delay}, StartRetryTimer{now.attempt, delay});
}

// Close while a dial is in progress: closed, and cancel that dial.
Step on(const Connecting& now, const CloseRequested&, const RetryPolicy&) {
    return changed(Closed{}, CancelDial{now.attempt});
}

// Connected + this session lost: dial again, counting from attempt 1.
// A loss report for some other (older) session is ignored.
Step on(const Connected& now, const ConnectionLost& event, const RetryPolicy&) {
    if (event.session != now.session) {
        return unchanged(now);
    }
    return changed(Connecting{1}, Dial{1});  // attempts start again at 1
}

// Close while connected: closed, and hang up the open session.
Step on(const Connected& now, const CloseRequested&, const RetryPolicy&) {
    return changed(Closed{}, HangUp{now.session});
}

// Waiting + the timer for the attempt that failed: dial the next attempt.
// A timer started for some other attempt is old and ignored.
Step on(const WaitingToRetry& now, const RetryTimerFired& event, const RetryPolicy&) {
    if (event.attempt != now.failed_attempt) {
        return unchanged(now);
    }
    const int next = now.failed_attempt + 1;
    return changed(Connecting{next}, Dial{next});
}

// Connect after close: the caller is wrong, so the verdict is rejected.
// The state is returned unchanged; Connection::handle turns this verdict
// into an exception.
Step on(const Closed& now, const ConnectRequested&, const RetryPolicy&) {
    return Step{now, std::nullopt, Verdict::rejected};
}

Step on(const Closed& now, const CloseRequested&, const RetryPolicy&) {
    return unchanged(now);  // closing twice is harmless
}

// Close from any other state (Idle, WaitingToRetry): nothing to clean up.
// A retry timer that fires later meets Closed and is ignored.
// `template <typename S>` makes this one function for every state type S.
// The three states with their own close handler (Connecting, Connected,
// Closed) use those instead, because a plain function that matches
// exactly beats a template.
template <typename S>
Step on(const S&, const CloseRequested&, const RetryPolicy&) {
    return changed(Closed{});
}

// A dial that succeeds when no dial is wanted (for example, after a
// close): hang up, or the session is never closed. This covers every
// state except Connecting, which has its own handler above.
template <typename S>
Step on(const S& now, const DialSucceeded& event, const RetryPolicy&) {
    return unchanged(now, HangUp{event.session});
}

// Every other cell: the event is late or repeated, or means nothing here.
// It matches any state S and any event E, so it is the least specific
// overload: the compiler picks it only when nothing above fits.
template <typename S, typename E>
Step on(const S& now, const E&, const RetryPolicy&) {
    return unchanged(now);
}
// [/snippet:handlers]

}  // namespace

// [snippet:transition]
Step transition(const State& state, const Event& event, const RetryPolicy& policy) {
    // Visiting two variants calls the lambda with the current alternative
    // of each, so `on` is chosen for this exact pair of types.
    // The lambda's `const auto&` parameters make it a template: the
    // compiler writes one version for each of the 5 x 6 = 30 pairs.
    // [&policy] lets the lambda use `policy` by reference, without a copy.
    // Whatever `on` returns, the lambda returns, and so does std::visit.
    return std::visit([&policy](const auto& now, const auto& happened) {
        return on(now, happened, policy);
    }, state, event);
}
// [/snippet:transition]

// [snippet:handle]
std::optional<Command> Connection::handle(const Event& event) {
    // 1. Work out the whole result first, into a local Step. transition can
    //    throw (copying a string may run out of memory), but it only reads
    //    state_, so a throw here leaves the connection exactly as it was.
    Step step = transition(state_, event, policy_);  // may throw; state_ untouched
    // 2. A rejected event is a bug in the caller: report it, change nothing.
    if (step.verdict == Verdict::rejected) {
        throw std::logic_error("rejected: " + describe(event) + " when " + describe(state_));
    }
    // 3. Commit. std::move lets state_ take over step.next's contents
    //    (such as the error string) instead of copying them.
    state_ = std::move(step.next);  // cannot throw: every state moves without throwing
    // 4. Hand the command, if any, to the caller, who must carry it out.
    return std::move(step.command);
}
// [/snippet:handle]

namespace {

// [snippet:overloaded]
// A set of lambdas as one callable; the deduction guide is needed by
// Clang 14, which cannot deduce F... from the braces without it.
// `typename... F` is a pack: any number of types, here one per lambda.
// Overloaded inherits from every lambda type at once (`: F...`), and the
// `using` line brings each lambda's call operator into Overloaded, so all
// of them become overloads of one operator(). Calling it with an Idle then
// runs the lambda that takes `const Idle&`.
template <typename... F>
struct Overloaded : F... {
    using F::operator()...;
};
// The deduction guide: "Overloaded built from lambdas of types F... is an
// Overloaded<F...>", so the caller never has to name the lambda types.
template <typename... F>
Overloaded(F...) -> Overloaded<F...>;
// [/snippet:overloaded]

std::string ms(std::chrono::milliseconds delay) { return std::to_string(delay.count()) + " ms"; }

}  // namespace

// [snippet:describe]
// Turns a state into text for the example's output, such as
// "connecting (attempt 2)".
// No catch-all here: a new state that is not listed does not compile.
// Each lambda returns a std::string, so every branch has the same type.
std::string describe(const State& state) {
    return std::visit(Overloaded{
        // `s.last_error ?` asks "is there an error?" (an optional converts to
        // true when it holds a value), and *s.last_error reads the string.
        // std::string("idle") makes the other branch a std::string too.
        [](const Idle& s) {
            return s.last_error ? "idle (gave up: " + *s.last_error + ")" : std::string("idle");
        },
        [](const Connecting& s) { return "connecting (attempt " + std::to_string(s.attempt) + ")"; },
        [](const Connected& s) {
            return "connected (session " + std::to_string(s.session.value) + ")";
        },
        [](const WaitingToRetry& s) {
            return "waiting " + ms(s.delay) + " after attempt " + std::to_string(s.failed_attempt);
        },
        [](const Closed&) { return std::string("closed"); },
    }, state);
}
// [/snippet:describe]

std::string describe(const Event& event) {
    return std::visit(Overloaded{
        [](const ConnectRequested&) { return std::string("connect requested"); },
        [](const DialSucceeded& e) {
            return "dial " + std::to_string(e.attempt) + " succeeded, session " +
                   std::to_string(e.session.value);
        },
        [](const DialFailed& e) {
            return "dial " + std::to_string(e.attempt) + " failed (" + e.reason + ")";
        },
        [](const ConnectionLost& e) {
            return "session " + std::to_string(e.session.value) + " lost";
        },
        [](const RetryTimerFired& e) {
            return "retry timer for attempt " + std::to_string(e.attempt) + " fired";
        },
        [](const CloseRequested&) { return std::string("close requested"); },
    }, event);
}

std::string describe(const Command& command) {
    return std::visit(Overloaded{
        [](const Dial& c) { return "dial (attempt " + std::to_string(c.attempt) + ")"; },
        [](const StartRetryTimer& c) {
            return "start retry timer, " + ms(c.delay) + " (attempt " + std::to_string(c.attempt) + ")";
        },
        [](const CancelDial& c) { return "cancel dial (attempt " + std::to_string(c.attempt) + ")"; },
        [](const HangUp& c) { return "hang up session " + std::to_string(c.session.value); },
    }, command);
}

}  // namespace conn
