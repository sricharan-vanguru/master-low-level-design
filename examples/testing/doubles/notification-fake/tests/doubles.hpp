#pragma once

// The test doubles for the reminder service's ports, one of each common
// kind. The appointment book's fake, MemoryBook, is in the library.

#include "reminders.hpp"

#include <lld_test.hpp>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <deque>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

namespace clinic {

// Lets LLD_CHECK_EQ print a report when a check fails.
inline std::ostream& operator<<(std::ostream& out, const RunReport& r) {
    return out << "{sent " << r.sent << ", rejected " << r.rejected << ", failed " << r.failed
               << "}";
}

}  // namespace clinic

namespace clinic::testing {

// [snippet:clock-fake]
// A fake clock: it really tells the time, but the time moves only when the test says so,
// with advance(). A test can go from 08:00 to 09:00 in one line, with no real waiting.
class ManualClock final : public Clock {
public:
    explicit ManualClock(Minutes start) : now_(start) {}  // the time the test begins at
    [[nodiscard]] Minutes now() const override { return now_; }
    void advance(Minutes by) { now_ += by; }  // a test-only control: move time forward

private:
    Minutes now_;
};
// [/snippet:clock-fake]

// [snippet:stub]
// A stub: gives the same canned answer, fixed in its constructor, to every call, and
// remembers nothing (send leaves its parameters unnamed: it never looks at them). Use it
// when the test cares about what the service does with the answer, not about the call.
class StubNotifier final : public Notifier {
public:
    explicit StubNotifier(SendResult answer) : answer_(answer) {}
    [[nodiscard]] SendResult send(const std::string&, const std::string&) override {
        return answer_;
    }

private:
    SendResult answer_;
};
// [/snippet:stub]

// [snippet:spy]
// A spy: records every call, in the public vector `calls`, for the test to look at
// afterwards. It answers from a script given to its constructor, front first, and says
// "sent" once the script runs out; with no script (the default), every send is "sent".
class SpyNotifier final : public Notifier {
public:
    struct Call {
        std::string phone;
        std::string text;
    };

    explicit SpyNotifier(std::deque<SendResult> script = {}) : script_(std::move(script)) {}

    [[nodiscard]] SendResult send(const std::string& phone, const std::string& text) override {
        calls.push_back({phone, text});  // copies both strings: the caller's may not last
        if (script_.empty()) return SendResult::sent;  // script used up
        const SendResult answer = script_.front();  // the next scripted answer...
        script_.pop_front();  // ...removed, so the call after gets the one after it
        return answer;
    }

    // The phones sent to, sorted: tests that use this do not depend on
    // the order the service sends in.
    [[nodiscard]] std::vector<std::string> phones() const {
        std::vector<std::string> out;
        for (const Call& c : calls) out.push_back(c.phone);
        std::sort(out.begin(), out.end());  // alphabetical order
        return out;
    }

    // The text of the first message to `phone`, or "" if there was none.
    [[nodiscard]] std::string text_sent_to(const std::string& phone) const {
        for (const Call& c : calls) {
            if (c.phone == phone) return c.text;  // the first match wins
        }
        return "";
    }

    std::vector<Call> calls;  // public, so a test can read calls.size() or calls[0].text

private:
    std::deque<SendResult> script_;  // a deque: removing from the front is cheap
};
// [/snippet:spy]

// [snippet:mock]
// A mock: with expect_send, the test lists the calls it expects, in order, before the
// code runs. A call that was not expected, or that comes in a different order or with
// different arguments, fails the test at once (it is reported as it happens, and the
// test carries on); verify() fails it if an expected call never came.
class MockNotifier final : public Notifier {
public:
    void expect_send(std::string phone, std::string text, SendResult answer) {  // queue one
        expected_.push_back({std::move(phone), std::move(text), answer});  // moved in
    }

    [[nodiscard]] SendResult send(const std::string& phone, const std::string& text) override {
        if (next_ == expected_.size()) {  // every expected call has already come
            ::lld::test::report_failure(__FILE__, __LINE__, "unexpected send to " + phone);
            return SendResult::sent;  // some answer is needed; the test has already failed
        }
        const Expected& e = expected_[next_++];  // use the next expectation, then step past it
        if (phone != e.phone || text != e.text) {  // not the call that was expected next
            ::lld::test::report_failure(__FILE__, __LINE__,
                                        "send to " + phone + ", expected send to " + e.phone);
        }
        // __FILE__ and __LINE__, used in the reports, are filled in by the compiler with
        // this file's name and the line they are written on, so a failure message points
        // here. The leading :: in ::lld::test means "look up lld from the top-level namespace".
        // Even a wrong call gets its scripted answer, so the code under test can carry on.
        return e.answer;
    }

    // Called by the test at the end: fails if some expected calls never happened. Without
    // it, a test whose code never called send at all would still pass. next_ never goes
    // past expected_.size(), so the subtraction below cannot wrap around.
    void verify() const {
        if (next_ != expected_.size()) {  // some expected calls are left over
            ::lld::test::report_failure(
                __FILE__, __LINE__,
                std::to_string(expected_.size() - next_) + " expected send(s) never came");
        }
    }

private:
    // One expected call: the arguments it must have, and the answer to give back.
    struct Expected {
        std::string phone;
        std::string text;
        SendResult answer;
    };
    std::vector<Expected> expected_;  // in the order the calls must come
    std::size_t next_ = 0;            // index of the next expected call; all before it came
};
// [/snippet:mock]

// [snippet:sleeper]
// Records each wait instead of waiting, so a retry test takes no time.
// The function from sleeper() refers to this object, so it must not
// outlive it.
struct RecordedWaits {
    std::vector<std::chrono::milliseconds> waits;  // every wait asked for, in order

    // Returns a Sleeper (a std::function) wrapping a lambda. `[this]` captures a pointer to
    // this RecordedWaits, so each call appends to this object's `waits`; it is that pointer
    // that would dangle if the Sleeper outlived the object.
    [[nodiscard]] Sleeper sleeper() {
        return [this](std::chrono::milliseconds wait) { waits.push_back(wait); };
    }
};
// [/snippet:sleeper]

}  // namespace clinic::testing
