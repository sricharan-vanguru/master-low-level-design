#include <iostream>
#include <stdexcept>
#include <string>

#include "chat_room.hpp"
#include "participants.hpp"

namespace {
void show(const Member& member) {
    std::cout << member.name() << " sees:\n";
    for (const std::string& line : member.inbox()) {
        std::cout << "  " << line << '\n';
    }
}
}  // namespace

int main() {
    // [snippet:usage]
    // The room owns everyone; ana, ben, and cai are references to the
    // Members inside it. The bot's reference is not needed, so it is not
    // kept. Each join sends a "joined" notice to everyone present, the
    // newcomer included (so cai's own list starts with "* cai joined").
    ChatRoom room;
    Member& ana = join_new<Member>(room, "ana");
    Member& ben = join_new<Member>(room, "ben");
    join_new<RulesBot>(room, "rulesbot", "be kind; no spam");
    Member& cai = join_new<Member>(room, "cai");

    // Everyone talks through the room, by name. The bot answers "!rules";
    // its answer is queued and reaches everyone after the question.
    room.post("ana", "hi all");
    room.post("cai", "!rules");
    room.block("ben", "cai");  // ben stops receiving cai's messages from here on
    room.post("cai", "anyone there?");
    room.send("ana", "ben", "lunch?");
    // dan never joined, so send throws instead of losing the message.
    try {
        room.send("ana", "dan", "hello");
    } catch (const std::invalid_argument& error) {
        std::cout << "error: " << error.what() << '\n';
    }

    show(cai);
    room.leave("cai");  // cai is destroyed here; the reference is not used again
    show(ana);
    show(ben);
    std::cout << "in the room: " << room.size() << '\n';
    // [/snippet:usage]
}
