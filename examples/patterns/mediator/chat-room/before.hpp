#pragma once

#include <set>
#include <string>
#include <vector>

namespace before {

// [snippet:before]
// Every member keeps links to every other member it has met, and checks
// the others' rules itself.
// The design without a mediator: members point straight at each other.
// Two members can talk only after one of them has called meet() on the
// other, so a room of four needs six meet() calls. The links are plain
// pointers (Member*) that observe, not own, so each member must remove
// itself from everyone's list before it is destroyed.
class Member final {
public:
    explicit Member(std::string name) : name_{std::move(name)} {}
    // Unlink on the way out, or the others keep a dangling pointer to
    // this member and the next post would use a destroyed object.
    ~Member() { leave(); }
    Member(const Member&) = delete;  // others hold its address
    Member& operator=(const Member&) = delete;

    void meet(Member& other);  // links both ways; every pair must meet once
    void leave();              // unlinks from everyone it met
    void post(const std::string& text);  // to every member it has met
    // To one member it has met; throws std::invalid_argument for anyone
    // else, even someone who exists but was never introduced.
    void send(const std::string& to, const std::string& text);
    void block(const std::string& name) { blocked_.insert(name); }

    const std::string& name() const { return name_; }
    const std::vector<std::string>& inbox() const { return inbox_; }

private:
    void deliver_from(const Member& sender, const std::string& line);

    std::string name_;
    std::vector<Member*> contacts_;  // everyone it has met
    std::set<std::string> blocked_;  // names whose messages it refuses
    std::vector<std::string> inbox_;
};
// [/snippet:before]

}  // namespace before
