// A title is the book as published. Members borrow copies, but they wait
// for titles: any copy of the book will do.
#pragma once

#include "types.hpp"

#include <algorithm>
#include <cstddef>
#include <deque>
#include <optional>
#include <string>

namespace library {

// [snippet:hold-queue]
// Step 2: the members waiting for one title, in the order they asked.
// The rule "a member waits at most once per title" is the queue's own,
// so it lives here and not in every caller.
// First come, first served: new members join at the back, and the front
// member is served first. Each function answers with a value (true or
// false, or an optional) instead of throwing, because "already waiting"
// is an ordinary answer at the desk. It is copied with its Title.
class HoldQueue {
public:
    // False if the member is already waiting.
    // position(member) is an optional: it converts to true when the member
    // has a place, so this refuses a second place for the same member.
    bool add(MemberId member) {
        if (position(member)) return false;
        waiting_.push_back(member);  // joins at the back
        return true;
    }
    // False if the member was not waiting.
    // std::find walks from the front and returns an iterator (a position)
    // at the first match, or end() if there is none. erase removes that
    // one entry, and everyone behind it moves up one place.
    bool remove(MemberId member) {
        const auto it = std::find(waiting_.begin(), waiting_.end(), member);
        if (it == waiting_.end()) return false;
        waiting_.erase(it);
        return true;
    }
    // The member who has waited longest, now served; nullopt if none.
    // front() is copied into `first` before pop_front() removes it; reading
    // front() of an empty deque is undefined, hence the check.
    std::optional<MemberId> pop() {
        if (waiting_.empty()) return std::nullopt;
        const MemberId first = waiting_.front();
        waiting_.pop_front();
        return first;
    }
    // 1 for the next member to be served; nullopt if not waiting.
    // `it - waiting_.begin()` is how many entries come before the match
    // (0 for the front); the + 1 turns that into a place counted from 1.
    // static_cast converts the signed difference to std::size_t, which is
    // safe because it is never negative.
    std::optional<std::size_t> position(MemberId member) const {
        const auto it = std::find(waiting_.begin(), waiting_.end(), member);
        if (it == waiting_.end()) return std::nullopt;
        return static_cast<std::size_t>(it - waiting_.begin()) + 1;
    }
    bool empty() const { return waiting_.empty(); }
    std::size_t size() const { return waiting_.size(); }

private:
    // A std::deque ("double-ended queue") adds at the back and removes from
    // the front cheaply, which is all a queue needs; it can also erase from
    // the middle, for a cancel. The front is the member who asked first.
    std::deque<MemberId> waiting_;
};
// [/snippet:hold-queue]

// [snippet:title]
// The same plain struct as step 1, with the single optional hold replaced
// by a whole queue. A new title starts with an empty HoldQueue{}.
struct Title {
    Isbn isbn;
    std::string name;
    std::string author;
    HoldQueue holds;  // step 1 had: std::optional<MemberId> hold;
};
// [/snippet:title]

}  // namespace library
