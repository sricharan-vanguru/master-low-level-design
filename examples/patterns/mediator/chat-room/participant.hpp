#pragma once

#include <string>
#include <utility>

#include "message.hpp"

// A forward declaration: says ChatRoom is a class, without its details.
// That is enough to use a ChatRoom& below, and it avoids including
// chat_room.hpp, which itself includes this file.
class ChatRoom;

// [snippet:participant]
// Anyone in a room: a person's chat window, or a bot. A participant
// never talks to another participant, only to the room it is given.
// It is the "colleague" interface of the pattern: each kind of
// participant derives from it and supplies receive().
class Participant {
public:
    // Virtual, because the room deletes participants through a pointer to
    // this base class; the derived destructor must run too.
    virtual ~Participant() = default;
    // No copies (and so, here, no moves either): the room hands out
    // references to the one object it owns, so each participant has an
    // identity that must not be duplicated.
    Participant(const Participant&) = delete;
    Participant& operator=(const Participant&) = delete;

    const std::string& name() const { return name_; }

    // Called by the room for each message this participant should see.
    // `room` is the room delivering it, for participants that answer.
    // `= 0`: pure virtual, so every kind of participant must define it.
    virtual void receive(const Message& message, ChatRoom& room) = 0;

protected:
    // Only derived classes (Member, RulesBot) can call this. The name is
    // fixed here and never changes, because the room finds people by name.
    explicit Participant(std::string name) : name_{std::move(name)} {}

private:
    std::string name_;
};
// [/snippet:participant]
