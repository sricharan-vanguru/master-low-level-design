#pragma once

#include <string>
#include <utility>
#include <vector>

#include "chat_room.hpp"
#include "message.hpp"
#include "participant.hpp"

// [snippet:member]
// A person's chat window: it shows what the room delivers.
// It stores each delivered message as one line of text, ready to show.
class Member final : public Participant {
public:
    // Passes the name on to the Participant part of the object.
    explicit Member(std::string name) : Participant{std::move(name)} {}
    void receive(const Message& message, ChatRoom& room) override;
    const std::vector<std::string>& inbox() const { return inbox_; }
private:
    std::vector<std::string> inbox_;  // lines as shown on screen
};
// [/snippet:member]

// [snippet:bot]
// Answers "!rules" in the room. It holds no pointer to the room: it
// answers through the room that delivered the message.
class RulesBot final : public Participant {
public:
    RulesBot(std::string name, std::string rules)
        : Participant{std::move(name)}, rules_{std::move(rules)} {}
    void receive(const Message& message, ChatRoom& room) override;
    int answered() const { return answered_; }  // how many "!rules" it answered
private:
    std::string rules_;
    int answered_ = 0;
};
// [/snippet:bot]
