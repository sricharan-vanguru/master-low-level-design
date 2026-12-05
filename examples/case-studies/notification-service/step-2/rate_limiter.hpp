#pragma once

#include <chrono>
#include <deque>
#include <map>
#include <string>
#include <utility>

#include "clock.hpp"
#include "message.hpp"

namespace notify {

// [snippet:rate-limiter]
// At most `max` messages to one user on a channel in any `per` window.
// The defaults are three an hour; {5, 30min} would be five per half hour.
struct RateLimit {
    int max = 3;
    std::chrono::seconds per{3600};
};
using RateLimits = std::map<Channel, RateLimit>;  // a channel not listed has no limit

// A sliding-window log: for each user and channel, the times of the
// messages sent within the last window. A log holds at most `max`
// times, plus any required messages sent past the limit; a log that
// empties is removed when it is next checked.
// Thread safety: not safe.
class RateLimiter {
public:
    // Throws std::invalid_argument for a max below 1 or a window that is
    // not positive.
    explicit RateLimiter(RateLimits limits);

    // When `user` may next be sent a message on `channel`: `now` if the
    // window has room, otherwise the moment enough of the oldest times
    // have left it. Drops the times that have left the window.
    [[nodiscard]] TimePoint next_slot(const std::string& user, Channel channel, TimePoint now);

    // Counts a message sent at `at`.
    void record(const std::string& user, Channel channel, TimePoint at);

private:
    using Key = std::pair<std::string, Channel>;
    RateLimits limits_;
    // A std::deque is a sequence that is quick to add to or remove from at
    // both ends; old times leave from the front.
    std::map<Key, std::deque<TimePoint>> sent_;  // each log in time order
};
// [/snippet:rate-limiter]

}  // namespace notify
