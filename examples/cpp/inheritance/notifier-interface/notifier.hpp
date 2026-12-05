// CPP-10 example: an abstract interface, two implementations, and a service
// that uses them only through the interface.
//
// Ownership: ReminderService owns its notifiers through
// std::unique_ptr<Notifier>; each notifier owns its own record of messages.
// Thread safety: none; a notifier or service must not be used from several
// threads at once.
#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace lld::inheritance {

struct Message {
    std::string recipient;
    std::string text;
};

// [snippet:interface]
// Interface: one way of delivering a reminder to a member. It says WHAT a
// channel can do (send a message, name itself) and nothing about HOW. It
// has no data members and no function bodies of its own, so it is a pure
// interface. Because its functions are pure virtual (`= 0`), the class is
// abstract: you cannot create a Notifier, only an object of a class that
// derives from it and supplies every function.
class Notifier {
public:
    // Virtual destructor: when a std::unique_ptr<Notifier> deletes an
    // EmailNotifier through its Notifier*, `virtual` makes C++ run
    // ~EmailNotifier first and then ~Notifier, so the derived part (its
    // outbox) is destroyed too. `= default` asks for the normal destructor.
    virtual ~Notifier() = default;  // deleting through Notifier* is safe

    // Delivers message. Returns false if this channel cannot deliver it.
    // `virtual` means a call through a Notifier& or Notifier* runs the
    // version of the real object (email or SMS), chosen at run time.
    // `= 0` means "no body here: every concrete channel must write one".
    [[nodiscard]] virtual bool send(const Message& message) = 0;
    // The channel's short name, such as "email". std::string_view is a
    // read-only view of characters stored elsewhere; here it views a string
    // literal, which lives for the whole program, so the view never dangles.
    [[nodiscard]] virtual std::string_view channel() const noexcept = 0;

protected:
    // Only derived classes may copy or move the base part, so a Notifier
    // can never be sliced out of a derived object. Declaring the destructor
    // above would stop the compiler from writing the moves for us, so the
    // copies and moves are all listed and defaulted here. Code outside the
    // hierarchy cannot call them, so `Notifier copy = email;` does not
    // compile. The default constructor must be listed too: declaring a copy
    // constructor removes the one the compiler would otherwise provide.
    Notifier() = default;
    Notifier(const Notifier&) = default;
    Notifier& operator=(const Notifier&) = default;
    Notifier(Notifier&&) = default;
    Notifier& operator=(Notifier&&) = default;
};
// [/snippet:interface]

// [snippet:implementations]
// Stand-in for a mail server: accepted messages are kept in an outbox.
// `: public Notifier` says an EmailNotifier IS A Notifier, so it can be
// passed wherever a Notifier& or Notifier* is expected.
class EmailNotifier : public Notifier {
public:
    // Accepts recipients that contain '@' and stores a copy of the message;
    // returns false, storing nothing, for any other recipient. `override`
    // asks the compiler to check that this really replaces Notifier::send:
    // a mismatch (a missing const, a different parameter) is then an error
    // instead of a silent new function.
    [[nodiscard]] bool send(const Message& message) override;
    [[nodiscard]] std::string_view channel() const noexcept override { return "email"; }
    [[nodiscard]] const std::vector<Message>& outbox() const noexcept { return outbox_; }

private:
    std::vector<Message> outbox_;
};

// final: no class may derive from SmsNotifier.
class SmsNotifier final : public Notifier {
public:
    // The longest text one SMS may carry. static: one value shared by the
    // class, not stored in each object. constexpr: fixed at compile time.
    static constexpr std::size_t max_length = 160;

    // Accepts recipients that start with '+' and texts up to max_length
    // characters (160 is allowed, 161 is not); returns false otherwise.
    [[nodiscard]] bool send(const Message& message) override;
    [[nodiscard]] std::string_view channel() const noexcept override { return "sms"; }
    [[nodiscard]] std::size_t sent() const noexcept { return sent_.size(); }

private:
    std::vector<Message> sent_;
};
// [/snippet:implementations]

// [snippet:service]
// Tries each channel in the order added until one accepts the message.
// Depends only on the Notifier interface, so new channels need no change here.
class ReminderService {
public:
    // Takes ownership of one channel. The parameter is a std::unique_ptr by
    // value, so the caller must hand it over with std::move (or pass a
    // fresh std::make_unique<...>()); afterwards the service alone owns it.
    // Throws std::invalid_argument if notifier is null.
    void add_channel(std::unique_ptr<Notifier> notifier);
    // Returns the channel that delivered the message, or "" if none could.
    [[nodiscard]] std::string remind(const Message& message);

private:
    // The channels, in the order they were added. Owning pointers, not
    // Notifier values: Notifier is abstract, and a vector of values would
    // slice each channel down to its base part. When the service is
    // destroyed, each unique_ptr deletes its channel (virtually, see above).
    std::vector<std::unique_ptr<Notifier>> channels_;  // owns; never null
};
// [/snippet:service]

}  // namespace lld::inheritance
