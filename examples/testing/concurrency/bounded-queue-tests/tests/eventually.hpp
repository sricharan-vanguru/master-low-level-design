#pragma once

#include <chrono>
#include <thread>

namespace shipping::testing {

// [snippet:eventually]
// Checks `reached` again and again until it is true, or `limit` has
// passed. A test waits for a state this way, never for a fixed time: it
// goes on as soon as the state is reached, and if a bug means it never
// is, the test fails instead of hanging. The limit is generous because it
// only matters when something is wrong.
//
// Reached is any callable returning bool, usually a lambda. Returns true
// once it is reached, false if the limit passes first. [[nodiscard]] makes
// the compiler warn if a caller ignores that answer; tests pass it to LLD_CHECK.
// The default limit is written in seconds and converts to milliseconds.
template <typename Reached>
[[nodiscard]] bool eventually(Reached reached,
                              std::chrono::milliseconds limit = std::chrono::seconds(10)) {
    // steady_clock only moves forward, so changing the computer's clock
    // cannot end the wait early or make it longer.
    const auto give_up = std::chrono::steady_clock::now() + limit;
    while (!reached()) {
        if (std::chrono::steady_clock::now() >= give_up) return false;
        // Let other threads run before asking again, instead of hogging the
        // processor; this is not a sleep for a guessed time.
        std::this_thread::yield();
    }
    return true;
}
// [/snippet:eventually]

}  // namespace shipping::testing
