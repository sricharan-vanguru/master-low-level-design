// ADV-04 example: the lifecycle of a client connection as a state machine
// whose impossible states cannot be written.
//
// Ownership: every state, event, and command is a value. Connection owns
// its current state. Thread safety: none; one thread delivers the events
// to one Connection.
#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>

namespace conn {

struct SessionId {
    std::uint64_t value = 0;
    friend bool operator==(SessionId, SessionId) = default;
};

// [snippet:states]
// The five states of the connection, one small struct each. Each state
// holds only the data that exists in that state, so a field that makes no
// sense there (a session while connecting, say) has nowhere to be stored.
// `bool operator==(...) const = default;` asks the compiler to write ==
// for us: it compares the members one by one, so tests can compare whole
// states with a single ==.

// Not connected and not trying. last_error is a std::optional<std::string>:
// empty after a normal start, or holding the reason if the last attempt
// used up its retries and gave up.
struct Idle {
    std::optional<std::string> last_error;  // set if the last attempt gave up
    bool operator==(const Idle&) const = default;
};
// A dial is in progress. Only this state has an attempt in progress.
struct Connecting {
    int attempt;  // 1 for the first dial, 2 for the first retry, ...
    bool operator==(const Connecting&) const = default;
};
// A session is open. Only this state has a session, so "closed but still
// holding a session" cannot be written.
struct Connected {
    SessionId session;
    bool operator==(const Connected&) const = default;
};
// A dial failed and a retry timer is running. It remembers which attempt
// failed (so a timer for an older attempt can be told apart) and how long
// the wait is.
struct WaitingToRetry {
    int failed_attempt;  // the attempt that failed; the next is one more
    std::chrono::milliseconds delay;  // a length of time in milliseconds
    bool operator==(const WaitingToRetry&) const = default;
};
struct Closed {  // final: nothing leaves it, and it carries no data
    bool operator==(const Closed&) const = default;
};

// The state itself: a std::variant holds exactly ONE of the listed types
// at a time, and knows which one. So a State is Idle, or Connecting, or
// ..., never two at once. The order matters only for index(): Idle is
// alternative 0, Connecting 1, and so on up to Closed at 4.
using State = std::variant<Idle, Connecting, Connected, WaitingToRetry, Closed>;
// [/snippet:states]

// [snippet:events]
// What can happen. Each event is a plain struct (a value), so it can be
// stored, queued, logged, or replayed in a test. Replies from the network
// and timers carry the attempt or session they belong to, so a late one
// can be recognised: a reply whose number does not match the current
// state is old news.
struct ConnectRequested {};  // the user asked to connect; no data needed
struct DialSucceeded {       // the network opened a session for a dial
    int attempt;             // which dial this reply belongs to
    SessionId session;       // the session the server opened
};
struct DialFailed {  // the network could not connect for a dial
    int attempt;
    std::string reason;  // kept in Idle if this was the last attempt
};
struct ConnectionLost {  // an open session dropped
    SessionId session;   // which session dropped
};
struct RetryTimerFired {
    int attempt;  // the failed attempt the timer was started for
};
struct CloseRequested {};  // the user asked to close, for good

// One event of any of the six kinds, in this order: index 0 is
// ConnectRequested, up to 5 for CloseRequested.
using Event = std::variant<ConnectRequested, DialSucceeded, DialFailed, ConnectionLost,
                           RetryTimerFired, CloseRequested>;
// [/snippet:events]

// [snippet:commands]
// What the machine asks the outside world to do. It never does it itself:
// it returns one of these, and the code that owns the network and the
// timers carries it out. That keeps the machine free of any network or
// clock, so it can be tested with plain values.
struct Dial {  // start dialing; the reply will carry this attempt number
    int attempt;
    bool operator==(const Dial&) const = default;
};
struct StartRetryTimer {  // wait `delay`, then deliver RetryTimerFired{attempt}
    int attempt;
    std::chrono::milliseconds delay;
    bool operator==(const StartRetryTimer&) const = default;
};
struct CancelDial {  // stop the dial in progress for this attempt
    int attempt;
    bool operator==(const CancelDial&) const = default;
};
struct HangUp {  // close this session on the server, so it is not leaked
    SessionId session;
    bool operator==(const HangUp&) const = default;
};

// One command of any of the four kinds (index 0 is Dial, 3 is HangUp).
using Command = std::variant<Dial, StartRetryTimer, CancelDial, HangUp>;
// [/snippet:commands]

// [snippet:step]
// What one event did, in one word. The tests check this as well as the
// next state, so "ignored" and "refused" are told apart.
enum class Verdict {
    changed,    // the state changed
    unchanged,  // the event was late, repeated, or had nothing to do here
    rejected,   // the caller asked for something impossible
};

// The whole result of one event: the state to move to (the same state if
// nothing changed), at most one command for the caller to carry out
// (std::nullopt when there is nothing to do), and the verdict.
struct Step {
    State next;
    std::optional<Command> command;
    Verdict verdict;
};

// The numbers that tune retries. They are the same in every state, so
// they live outside the variant. The defaults give 3 attempts, waiting
// 100 ms after the first failure and 200 ms after the second.
struct RetryPolicy {
    int max_attempts = 3;  // after a failure of this attempt, give up
    std::chrono::milliseconds first_delay{100};
    std::chrono::milliseconds max_delay{2000};

    // first_delay, doubled after each failure, but never more than max_delay.
    // With the defaults: 1 gives 100 ms, 2 gives 200 ms, 5 gives 1600 ms,
    // and 6 or more give 2000 ms.
    [[nodiscard]] std::chrono::milliseconds delay_after(int failed_attempt) const;
};

// The whole state machine. A pure function: it reads its arguments and
// returns the result, with no side effects, so it is tested without a
// network or a clock. It takes everything by const reference (reads, no
// copy) and builds a brand-new Step; the `state` passed in is not changed.
[[nodiscard]] Step transition(const State& state, const Event& event, const RetryPolicy& policy);
// [/snippet:step]

// [snippet:connection]
// Holds the current state and applies events to it, one at a time. All
// the decisions are made by transition(); this class only stores the
// result and refuses events that transition() rejects.
class Connection {
public:
    // `explicit` stops a RetryPolicy from turning into a Connection by
    // accident. The policy is copied in (it is a few small numbers).
    explicit Connection(RetryPolicy policy) : policy_(policy) {}

    // Applies one event and returns the command the caller must carry
    // out, if any. Throws std::logic_error for a rejected event, and
    // leaves the state unchanged if anything throws.
    [[nodiscard]] std::optional<Command> handle(const Event& event);

    // A read-only view of the current state. The reference points into
    // this object, so it is only good while the Connection lives, and it
    // shows the new state after the next handle().
    [[nodiscard]] const State& state() const noexcept { return state_; }

private:
    RetryPolicy policy_;
    State state_ = Idle{};  // every connection starts idle, with no error
};
// [/snippet:connection]

[[nodiscard]] std::string describe(const State& state);
[[nodiscard]] std::string describe(const Event& event);
[[nodiscard]] std::string describe(const Command& command);

}  // namespace conn
