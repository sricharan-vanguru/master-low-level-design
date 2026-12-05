// ADV-04 example: one connection's life, driven by a script of events.
#include "connection.hpp"

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <vector>

// [snippet:main]
// Plays a fixed list of events through one Connection and prints, for
// each one, the event, the command it produced (if any), and the state
// after it. There is no real network or timer: the script stands in for
// them, and the printed commands are what real code would carry out.
int main() {
    using namespace conn;
    Connection connection(RetryPolicy{});  // default policy: 3 attempts, from 100 ms
    std::cout << "start: " << describe(connection.state()) << '\n';

    // The events a real network and timer would deliver, in order. Each
    // brace item builds one event struct, which is stored in the vector
    // as an Event variant.
    const std::vector<Event> script = {
        ConnectRequested{},
        DialFailed{1, "refused"},  // attempt 1 fails: wait, then retry
        RetryTimerFired{1},
        DialSucceeded{2, SessionId{17}},
        ConnectRequested{},  // already connected: nothing to do
        ConnectionLost{SessionId{17}},
        CloseRequested{},
        DialSucceeded{1, SessionId{18}},  // arrived after the cancel: hang it up
        ConnectRequested{},  // closed for good: rejected
    };

    for (const Event& event : script) {
        std::cout << describe(event) << '\n';
        try {
            // `if (const auto command = ...)` declares `command` (an optional
            // Command) and tests it in one go: the body runs only when handle
            // returned a command. *command reads the Command inside it.
            if (const auto command = connection.handle(event)) {
                std::cout << "  do: " << describe(*command) << '\n';
            }
        } catch (const std::logic_error& error) {
            // handle threw because the event was rejected; print why and go on.
            std::cout << "  " << error.what() << '\n';
        }
        std::cout << "  now " << describe(connection.state()) << '\n';
    }
}
// [/snippet:main]
