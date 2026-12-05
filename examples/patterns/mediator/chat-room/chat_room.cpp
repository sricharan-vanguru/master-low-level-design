#include "chat_room.hpp"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
void refuse_while(bool delivering, const char* what) {
    if (delivering) {
        throw std::logic_error{std::string{"cannot "} + what +
                               " while messages are being delivered"};
    }
}
}  // namespace

Participant* ChatRoom::find(const std::string& name) const {
    for (const auto& participant : present_) {
        if (participant->name() == name) {
            return participant.get();
        }
    }
    return nullptr;
}

Participant& ChatRoom::require(const std::string& name) const {
    if (Participant* participant = find(name)) {
        return *participant;
    }
    throw std::invalid_argument{"no member named " + name};
}

// [snippet:membership]
// Check everything first, then change. refuse_while (a helper earlier in
// this file) throws std::logic_error if a delivery is running. find
// returns null when the name is free, so `if (find(...))` means "taken".
Participant& ChatRoom::join(std::unique_ptr<Participant> participant) {
    refuse_while(delivering_, "join");
    if (!participant) {
        throw std::invalid_argument{"no participant to join"};
    }
    if (participant->name().empty()) {
        throw std::invalid_argument{"a participant needs a name"};
    }
    if (find(participant->name())) {
        throw std::invalid_argument{participant->name() + " is already here"};
    }
    // The reference is taken before the move: afterwards `participant` is
    // null, but the object has not moved, and present_ now owns it.
    Participant& joined = *participant;
    present_.push_back(std::move(participant));
    // A room notice (empty from and to) to everyone present, including the
    // newcomer. If a receiver throws during it, join throws, but the
    // newcomer is already in the room.
    enqueue({"", "", joined.name() + " joined"});
    return joined;
}

void ChatRoom::leave(std::string name) {
    refuse_while(delivering_, "leave");
    require(name);  // only for its check: throws if nobody has this name
    // std::erase_if removes every element the lambda says yes to. Erasing
    // the unique_ptr destroys the participant. `name` is this function's
    // own copy, so it is still valid after the participant is gone.
    std::erase_if(present_, [&](const auto& participant) { return participant->name() == name; });
    // Forget the blocks made by or against them, so a later newcomer with
    // the same name starts with none.
    std::erase_if(blocks_, [&](const auto& block) {
        return block.first == name || block.second == name;
    });
    enqueue({"", "", name + " left"});  // they are gone, so they do not see it
}
// [/snippet:membership]

// [snippet:rules]
// post, send, and block check every name first (require throws for an
// unknown one), so a mistake is an error, not a lost message. post and
// send never deliver directly: they build a Message and hand it to
// enqueue, which delivers it now or, during a delivery, a little later.
void ChatRoom::post(const std::string& from, std::string text) {
    require(from);
    enqueue({from, "", std::move(text)});
}

void ChatRoom::send(const std::string& from, const std::string& to, std::string text) {
    require(from);
    require(to);
    enqueue({from, to, std::move(text)});
}

void ChatRoom::block(const std::string& who, const std::string& blocked) {
    require(who);
    require(blocked);
    blocks_.insert({who, blocked});  // a set: blocking twice is harmless
}

// Every delivery rule is here, in one function.
// Should `reader` receive `message`? Each rule that says no returns false
// at once; a message that passes them all is delivered. A room notice has
// an empty `from`, which matches no reader's name and no block, so every
// present participant gets it.
bool ChatRoom::wants(const Participant& reader, const Message& message) const {
    if (reader.name() == message.from) {
        return false;  // nobody receives their own message
    }
    if (!message.to.empty() && message.to != reader.name()) {
        return false;  // a direct message for someone else
    }
    // Last rule: has this reader blocked this sender?
    return !blocks_.contains({reader.name(), message.from});
}
// [/snippet:rules]

// [snippet:delivery]
// A message posted while another is being delivered (a bot answering)
// waits in the queue, so everyone sees a message before any reply to it.
// The first call (from post, send, join, or leave in the app) finds
// delivering_ false and runs the loop until the queue is empty. A call
// made during that loop, from inside some receive(), only adds to the
// queue and returns. If a receive throws, catch (...) catches any
// exception, drops the queue, resets the flag so the room still works,
// and `throw;` passes the same exception on to the caller.
void ChatRoom::enqueue(Message message) {
    pending_.push_back(std::move(message));
    if (delivering_) {
        return;  // the loop below, further up the call stack, will deliver it
    }
    delivering_ = true;
    try {
        while (!pending_.empty()) {
            // Move the front message into a local and remove it from the
            // queue before delivering, so a reply pushed during deliver
            // goes behind it and the message being delivered stays put.
            const Message next = std::move(pending_.front());
            pending_.pop_front();
            deliver(next);
        }
    } catch (...) {
        pending_.clear();  // drop what was queued behind the failure
        delivering_ = false;
        throw;
    }
    delivering_ = false;
}

// One message to every present participant that wants() it, in joining
// order. `*this` passes this room to receive, so a bot can answer.
void ChatRoom::deliver(const Message& message) {
    // join and leave are refused while delivering, so present_ cannot
    // change during this loop.
    for (const auto& reader : present_) {
        if (wants(*reader, message)) {
            reader->receive(message, *this);
        }
    }
}
// [/snippet:delivery]
