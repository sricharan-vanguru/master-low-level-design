// CPP-10 example: the non-virtual interface (NVI) idea. The public function
// is not virtual, so the base class enforces the contract for every channel;
// derived classes override only a private step.
//
// Ownership: each channel owns its own records. Thread safety: none.
#pragma once

#include "notifier.hpp"

#include <string>
#include <vector>

namespace lld::inheritance {

// [snippet:nvi]
// A base class that enforces its own rules for every channel. Outside code
// calls the public, NON-virtual send; send does the checks and counting and
// calls the private virtual deliver for the one step that differs per
// channel. A derived class can change only that step, so it can never skip
// the checks.
class CheckedChannel {
public:
    // Virtual for the same reason as Notifier's: channels may be deleted
    // through a CheckedChannel pointer.
    virtual ~CheckedChannel() = default;

    // Not virtual: every channel gets the same checks and counting.
    // Returns false for an empty recipient or text, or if delivery fails.
    bool send(const Message& message) {
        // 1. Reject a bad message before any channel sees it.
        if (message.recipient.empty() || message.text.empty()) return false;
        // 2. The virtual call: runs the derived class's deliver, for example
        //    LogChannel::deliver below.
        if (!deliver(message)) return false;
        // 3. Count only deliveries that succeeded.
        ++delivered_;
        return true;
    }
    [[nodiscard]] int delivered() const noexcept { return delivered_; }

protected:
    CheckedChannel() = default;
    CheckedChannel(const CheckedChannel&) = default;
    CheckedChannel& operator=(const CheckedChannel&) = default;
    CheckedChannel(CheckedChannel&&) = default;
    CheckedChannel& operator=(CheckedChannel&&) = default;

private:
    // The customization point. Called only with a valid message. Private, so
    // outside code cannot call it and bypass send; a derived class may still
    // override a private virtual function, which C++ allows.
    virtual bool deliver(const Message& message) = 0;

    int delivered_ = 0;
};

// A channel that "delivers" by writing a line to a list. It supplies only
// deliver; the checks and the count come from CheckedChannel::send.
class LogChannel final : public CheckedChannel {
public:
    [[nodiscard]] const std::vector<std::string>& lines() const noexcept { return lines_; }

private:
    // Builds a line such as "ada@example.org: Emma is due" and keeps it.
    // Always succeeds, because send has already checked the message.
    bool deliver(const Message& message) override {
        lines_.push_back(message.recipient + ": " + message.text);
        return true;
    }

    std::vector<std::string> lines_;
};
// [/snippet:nvi]

}  // namespace lld::inheritance
