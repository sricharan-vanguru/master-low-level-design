#pragma once

// Better than ask_style, still flawed: each member's facts are now kept
// together in one object, but the gym still reads those facts through
// getters and setters and applies every rule itself.

#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "gym.hpp"

namespace getter_style {

using gym::CheckIn;
using gym::Day;
using gym::MemberId;

// [snippet:getter-style]
// BETTER, STILL FLAWED: one member's facts are kept together in one object,
// but the object has no rules. It is a bag of data with a getter to read
// each fact and a setter to overwrite it.
class Member {
public:
    // visits: std::nullopt means unlimited.
    Member(MemberId id, std::string name, Day last_day, std::optional<int> visits)
        : id_(id), name_(std::move(name)), last_day_(last_day), visits_left_(visits) {}

    MemberId id() const { return id_; }
    bool is_suspended() const { return suspended_; }
    // The setters are the flaw: any code can call set_visits_left(5) or
    // set_suspended(false), so the rules in Gym::check_in can be skipped.
    void set_suspended(bool suspended) { suspended_ = suspended; }
    Day last_day() const { return last_day_; }
    std::optional<int> visits_left() const { return visits_left_; }
    void set_visits_left(std::optional<int> visits) { visits_left_ = visits; }
    void add_visit_day(Day day) { visit_days_.push_back(day); }

private:
    MemberId id_;
    std::string name_;
    Day last_day_;
    std::optional<int> visits_left_;
    bool suspended_ = false;
    std::vector<Day> visit_days_;
};

// The gym reads the member's facts through the getters, decides for the
// member, and writes the result back through the setters ("ask, then
// decide"), instead of telling the member what it wants.
class Gym {
public:
    explicit Gym(int capacity) : capacity_(capacity) {}

    // Same as the final design: try_emplace adds the member only if the ID
    // is new, and .second says whether it did.
    bool enrol(Member member) {
        const MemberId id = member.id();
        return members_.try_emplace(id, std::move(member)).second;
    }

    CheckIn check_in(MemberId id, Day today) {
        // find returns an iterator to the (ID, Member) entry, or end() if
        // there is none. It never inserts, unlike operator[].
        const auto found = members_.find(id);
        if (found == members_.end()) return CheckIn::unknown_member;
        if (inside_.contains(id)) return CheckIn::already_inside;
        if (static_cast<int>(inside_.size()) >= capacity_) return CheckIn::gym_full;
        // Every rule below is about the member, but the gym applies it.
        // found->second is the Member in the map entry (found->first is the
        // ID). `Member&` is a reference to it, not a copy, so the setters
        // below change the member stored in the map.
        Member& member = found->second;
        if (member.is_suspended()) return CheckIn::suspended;
        if (today > member.last_day()) return CheckIn::membership_expired;
        const std::optional<int> left = member.visits_left();
        // `left &&` checks the optional holds a number (a pass) before *left
        // reads it. An empty optional means unlimited: never out of visits.
        if (left && *left == 0) return CheckIn::no_visits_left;
        // Ask for the data, decide, then change the same object: the warning
        // sign that "tell, don't ask" is broken. Other code that admits
        // members has to repeat these checks in this order.
        if (left) member.set_visits_left(*left - 1);
        member.add_visit_day(today);
        inside_.insert(id);
        return CheckIn::admitted;
    }

    void check_out(MemberId id) { inside_.erase(id); }

private:
    int capacity_;
    std::map<MemberId, Member> members_;
    std::set<MemberId> inside_;
};
// [/snippet:getter-style]

}  // namespace getter_style
