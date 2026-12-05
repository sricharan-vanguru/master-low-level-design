#include "rate_limiter.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>

namespace notify {

RateLimiter::RateLimiter(RateLimits limits) : limits_(std::move(limits)) {
    for (const auto& [channel, limit] : limits_) {
        if (limit.max < 1 || limit.per.count() <= 0) {
            throw std::invalid_argument("a rate limit needs a max of at least 1 and a positive window");
        }
    }
}

// [snippet:next-slot]
// Not const: it prunes the log as it answers. The answer is never
// earlier than now.
TimePoint RateLimiter::next_slot(const std::string& user, Channel channel, TimePoint now) {
    const auto limit = limits_.find(channel);
    if (limit == limits_.end()) return now;  // this channel has no limit
    const auto log = sent_.find(Key{user, channel});
    if (log == sent_.end()) return now;  // nothing sent to this user lately

    std::deque<TimePoint>& times = log->second;  // a reference: pruning changes the stored log
    const std::chrono::seconds per = limit->second.per;
    // The window is (now - per, now]. A time at or before now - per has
    // left it; the log is in order, so those are all at the front.
    while (!times.empty() && times.front() <= now - per) times.pop_front();
    if (times.empty()) {
        sent_.erase(log);  // drop the empty log; `times` must not be used after this
        return now;
    }
    // max is an int (checked to be at least 1); size() is a std::size_t.
    // The cast makes both the same unsigned type before they are compared.
    const auto max = static_cast<std::size_t>(limit->second.max);
    if (times.size() < max) return now;  // room for one more
    // The window has room once all but max - 1 of these times have left it.
    // Index size - max is the last of the times that must leave: with max
    // 3 and four times, it is times[1], so times[0] and times[1] go and
    // two remain. A time leaves exactly `per` after it was sent.
    return times[times.size() - max] + per;
}

// Adds one sent message to the user's log for that channel.
void RateLimiter::record(const std::string& user, Channel channel, TimePoint at) {
    if (!limits_.contains(channel)) return;  // no limit: nothing to remember
    // operator[] makes an empty log the first time this user and channel
    // are seen.
    std::deque<TimePoint>& times = sent_[Key{user, channel}];
    // The wall clock can be set back, so insert in order, not at the end.
    // upper_bound finds the first time later than `at` (a binary search,
    // which needs the log sorted); inserting there keeps it sorted. It
    // is usually end(), so this is usually an append.
    times.insert(std::upper_bound(times.begin(), times.end(), at), at);
}
// [/snippet:next-slot]

}  // namespace notify
