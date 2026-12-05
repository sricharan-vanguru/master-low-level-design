#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "before.hpp"
#include "chat_room.hpp"
#include "lld_test.hpp"
#include "participants.hpp"

namespace {
// A participant for tests: records what it receives as "from>text", then
// runs an optional action, so a test can make it act during a delivery.
class Probe final : public Participant {
public:
    explicit Probe(std::string name) : Participant{std::move(name)} {}
    void receive(const Message& message, ChatRoom& room) override {
        if (!message.from.empty()) {
            heard.push_back(message.from + '>' + message.text);
        }
        if (action) {
            action(room);
        }
    }
    std::vector<std::string> heard;  // room notices are not recorded
    std::function<void(ChatRoom&)> action;
};

// "a b c": the list as one string, so a failed check prints it.
std::string joined(const std::vector<std::string>& words) {
    std::string text;
    for (const std::string& word : words) {
        text += (text.empty() ? "" : " ") + word;
    }
    return text;
}
}  // namespace

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false. LLD_CHECK_EQ(actual, expected) does the same
// for actual == expected and also prints both values when they differ.
// They come from the site's small test header, lld_test.hpp.
//
// Three members, but only two introductions: ana knows ben, ben knows cai.
// ana's post reaches ben and silently misses cai.
LLD_TEST(before_a_member_reaches_only_the_members_it_has_met) {
    before::Member ana{"ana"};
    before::Member ben{"ben"};
    before::Member cai{"cai"};
    ana.meet(ben);
    ben.meet(cai);  // nobody introduced ana and cai
    ana.post("hi");
    LLD_CHECK_EQ(ben.inbox().size(), std::size_t{1});
    LLD_CHECK(cai.inbox().empty());  // three members need three meet calls
}
// [/snippet:before-tests]

// [snippet:tests]
// Most tests use Probe, a test-only participant defined above this
// excerpt. It records each message it receives as "from>text" in its
// `heard` list (room notices, with no sender, are skipped), and then runs
// its `action`, if one is set: a std::function, a variable that holds any
// callable, here a lambda that takes the room. That lets a test make a
// participant act in the middle of a delivery. joined(list), also defined
// above, turns a list into one string such as "ana>hi bot>be kind", so a
// failed check prints the whole list.
//
// static_assert is checked by the compiler: the file does not compile if
// the condition is false. These prove a Member can be neither copied nor
// moved, so the room's references always point at the one real object.
static_assert(!std::is_copy_constructible_v<Member>);
static_assert(!std::is_move_constructible_v<Member>);

// FR-1: a post goes to everyone present except the sender.
LLD_TEST(a_post_reaches_everyone_but_the_sender) {
    ChatRoom room;
    Probe& ana = join_new<Probe>(room, "ana");
    Probe& ben = join_new<Probe>(room, "ben");
    Probe& cai = join_new<Probe>(room, "cai");
    room.post("ana", "hi");
    LLD_CHECK(ana.heard.empty());
    LLD_CHECK_EQ(joined(ben.heard), std::string{"ana>hi"});
    LLD_CHECK_EQ(joined(cai.heard), std::string{"ana>hi"});
}

// FR-2: a direct message reaches cai only; neither ana nor ben hears it.
LLD_TEST(a_direct_message_reaches_only_its_recipient) {
    ChatRoom room;
    Probe& ana = join_new<Probe>(room, "ana");
    Probe& ben = join_new<Probe>(room, "ben");
    Probe& cai = join_new<Probe>(room, "cai");
    room.send("ana", "cai", "psst");
    LLD_CHECK(ana.heard.empty());
    LLD_CHECK(ben.heard.empty());
    LLD_CHECK_EQ(joined(cai.heard), std::string{"ana>psst"});
}

// FR-3: ben blocked ana, so ben hears neither ana's post nor even their
// direct message to ben, while cai still hears the post.
LLD_TEST(blocking_hides_one_sender_from_one_reader) {
    ChatRoom room;
    join_new<Probe>(room, "ana");
    Probe& ben = join_new<Probe>(room, "ben");
    Probe& cai = join_new<Probe>(room, "cai");
    room.block("ben", "ana");
    room.post("ana", "one");
    room.send("ana", "ben", "two");
    LLD_CHECK(ben.heard.empty());
    LLD_CHECK_EQ(joined(cai.heard), std::string{"ana>one"});
}

// FR-5: `late` joined after the bot, so the room reaches it after the
// bot has already answered. The answer was queued, so `late` still hears
// the question first, then the answer. ana, the sender, hears only the
// answer.
LLD_TEST(everyone_sees_a_message_before_any_reply_to_it) {
    ChatRoom room;
    Probe& ana = join_new<Probe>(room, "ana");
    const RulesBot& bot = join_new<RulesBot>(room, "bot", "be kind");
    Probe& late = join_new<Probe>(room, "late");  // after the bot in the room
    room.post("ana", "!rules");
    LLD_CHECK_EQ(bot.answered(), 1);
    LLD_CHECK_EQ(joined(ana.heard), std::string{"bot>be kind"});
    LLD_CHECK_EQ(joined(late.heard), std::string{"ana>!rules bot>be kind"});
}

// After ana leaves, only ben is left in the room, and the name "ana" is
// unknown (post throws). A new participant may take the name "ana", and
// ben hears them: ben's old block on ana was removed on leaving.
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// an exception of that type.
LLD_TEST(leaving_removes_the_participant_and_its_blocks) {
    ChatRoom room;
    join_new<Probe>(room, "ana");
    Probe& ben = join_new<Probe>(room, "ben");
    room.block("ben", "ana");
    room.leave("ana");
    LLD_CHECK_EQ(room.size(), std::size_t{1});
    LLD_CHECK_THROWS(room.post("ana", "still here?"), std::invalid_argument);
    join_new<Probe>(room, "ana");  // a new participant who reuses the name
    room.post("ana", "hello");
    LLD_CHECK_EQ(joined(ben.heard), std::string{"ana>hello"});
}

// ben.name() is a reference into ben, who is destroyed by leave. leave takes
// its parameter by value, so it works on a copy and this is safe.
LLD_TEST(a_participant_can_be_removed_by_its_own_name) {
    ChatRoom room;
    Probe& ana = join_new<Probe>(room, "ana");
    const Probe& ben = join_new<Probe>(room, "ben");
    room.leave(ben.name());  // the name is copied before ben is destroyed
    LLD_CHECK_EQ(room.size(), std::size_t{1});
    LLD_CHECK(ana.heard.empty());
}

// Each bad call throws std::invalid_argument: no participant at all, an
// empty name, a name already present, and three uses of the unknown
// "dan". None of them changed the room: only ana is still there.
LLD_TEST(the_room_refuses_bad_participants_and_unknown_names) {
    ChatRoom room;
    join_new<Probe>(room, "ana");
    LLD_CHECK_THROWS(room.join(nullptr), std::invalid_argument);
    LLD_CHECK_THROWS(join_new<Probe>(room, ""), std::invalid_argument);
    LLD_CHECK_THROWS(join_new<Probe>(room, "ana"), std::invalid_argument);
    LLD_CHECK_THROWS(room.send("ana", "dan", "hi"), std::invalid_argument);
    LLD_CHECK_THROWS(room.block("ana", "dan"), std::invalid_argument);
    LLD_CHECK_THROWS(room.leave("dan"), std::invalid_argument);
    LLD_CHECK_EQ(room.size(), std::size_t{1});
}

// ben tries to remove ana from inside their receive(). leave throws
// std::logic_error; it passes up through enqueue, which resets the room,
// and out of post. Setting action to nullptr empties the std::function.
// Then a normal post shows the room still works and nobody was removed.
LLD_TEST(membership_cannot_change_during_a_delivery) {
    ChatRoom room;
    Probe& ana = join_new<Probe>(room, "ana");
    Probe& ben = join_new<Probe>(room, "ben");
    ben.action = [](ChatRoom& r) { r.leave("ana"); };
    LLD_CHECK_THROWS(room.post("ana", "hi"), std::logic_error);
    ben.action = nullptr;
    LLD_CHECK_EQ(room.size(), std::size_t{2});
    room.post("ben", "still working");  // the room recovered
    LLD_CHECK_EQ(joined(ana.heard), std::string{"ben>still working"});
}

// Order in the room: ana, bot, thrower. ana posts "!rules": the bot
// queues its answer, then thrower throws. The exception reaches post's
// caller, and the queued answer is dropped, so ana never hears it. The
// room still delivers the next message.
LLD_TEST(a_throwing_participant_drops_the_queued_replies) {
    ChatRoom room;
    Probe& ana = join_new<Probe>(room, "ana");
    join_new<RulesBot>(room, "bot", "be kind");
    Probe& thrower = join_new<Probe>(room, "thrower");
    thrower.action = [](ChatRoom&) { throw std::runtime_error{"boom"}; };
    LLD_CHECK_THROWS(room.post("ana", "!rules"), std::runtime_error);
    thrower.action = nullptr;
    LLD_CHECK(ana.heard.empty());  // the bot's queued reply was dropped
    room.post("thrower", "sorry");
    LLD_CHECK_EQ(joined(ana.heard), std::string{"thrower>sorry"});
}
// [/snippet:tests]
