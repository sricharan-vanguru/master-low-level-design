#pragma once

#include <cstddef>
#include <deque>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "message.hpp"
#include "participant.hpp"

// [snippet:room]
// Knows who is present and decides who receives what. Participants know
// only the room. Single-threaded.
// This is the mediator. Every message goes in through post() or send(),
// and the room alone chooses who receives it (the rules are in wants()).
// It owns every participant through a std::unique_ptr, so when a
// participant leaves, or the room is destroyed, the participant is too.
// join() and leave() throw std::logic_error if called during a delivery
// (from inside some participant's receive()).
class ChatRoom final {
public:
    // Takes ownership. Throws std::invalid_argument for a null participant,
    // an empty name, or a name already present. The reference stays valid
    // until that participant leaves or the room is destroyed.
    Participant& join(std::unique_ptr<Participant> participant);
    // Throws if not present. Takes a copy of the name, because the
    // participant, and so its name_, is destroyed here.
    void leave(std::string name);

    // post, send, and block throw std::invalid_argument for a name that is
    // not present. `text` is taken by value and moved into the Message.
    void post(const std::string& from, std::string text);  // to everyone else
    void send(const std::string& from, const std::string& to, std::string text);
    // From now on, `who` no longer receives messages from `blocked`. One
    // way only: `blocked` still receives messages from `who`.
    void block(const std::string& who, const std::string& blocked);

    std::size_t size() const { return present_.size(); }

private:
    Participant* find(const std::string& name) const;  // null if absent
    // Like find, but throws std::invalid_argument instead of returning null.
    Participant& require(const std::string& name) const;
    bool wants(const Participant& reader, const Message& message) const;
    void enqueue(Message message);
    void deliver(const Message& message);

    std::vector<std::unique_ptr<Participant>> present_;  // in joining order
    std::set<std::pair<std::string, std::string>> blocks_;  // (who, blocked)
    // A queue: messages join at the back and are delivered from the front,
    // in the order they were posted.
    std::deque<Message> pending_;  // posted, not yet delivered
    bool delivering_ = false;  // true while enqueue's loop is running
};
// [/snippet:room]

// [snippet:join-new]
// Creates a T in the room and returns it as a T&, valid until it leaves.
// T is the participant class, such as Member; Args... stands for any
// number of arguments of any types, here the ones T's constructor takes.
// join_new<Member>(room, "ana") makes a Member named "ana". The caller
// gets back a Member&, not just a Participant&, so it can use inbox().
template <typename T, typename... Args>
T& join_new(ChatRoom& room, Args&&... args) {
    // std::forward hands each argument on exactly as it was given, so a
    // temporary can be moved rather than copied.
    auto participant = std::make_unique<T>(std::forward<Args>(args)...);
    // Take the reference first: the move below empties `participant`, but
    // the object itself stays where it is, now owned by the room.
    T& joined = *participant;
    // If join refuses the participant (a bad or duplicate name, or a call
    // during a delivery), the object is destroyed and nothing is returned.
    // If a receiver throws during the "joined" notice, join throws too, but
    // the newcomer is already in the room and stays there.
    room.join(std::move(participant));
    return joined;
}
// [/snippet:join-new]
