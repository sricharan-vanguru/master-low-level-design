#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>

#include "membership.hpp"

// Flawed on purpose: the first design most people write. It works (the tests
// show that it gives the same answers), but one class keeps every fact about
// every member in parallel maps and applies every rule itself.
namespace ask_style {

// [snippet:ask-style]
// FLAWED: every fact about every member lives in this one class, one map
// per fact, all keyed by the same int ID, and check_in applies every rule
// itself. It gives the right answers; the trouble is the cost of change.
class Gym {
public:
    // Unlike the final design, a capacity of 0 or less is not refused.
    explicit Gym(int capacity) : capacity_(capacity) {}

    // visits: -1 means unlimited.
    // `map[key] = value` creates the entry if the key is missing, so these
    // four lines write one member's facts into four separate maps. Nothing
    // checks for an ID that is already enrolled: enrolling it again
    // silently overwrites the old facts. The fifth map, visit_days_, is not
    // written here at all; operator[] creates its entry on the first visit.
    void enrol(int id, std::string name, gym::Day last_day, int visits) {
        names_[id] = std::move(name);
        last_day_[id] = last_day;
        visits_left_[id] = visits;
        suspended_[id] = false;
    }

    // Every rule, about the building, the member, and the membership, sits
    // in this one function. The result is text, so a caller who compares
    // it against a misspelled string gets no compiler error.
    std::string check_in(int id, gym::Day today) {
        // names_ stands for "is enrolled". The other maps are trusted to
        // have an entry for every ID that names_ has.
        if (!names_.contains(id)) return "unknown member";
        if (inside_.contains(id)) return "already inside";
        if (static_cast<int>(inside_.size()) >= capacity_) return "gym full";
        // These reads use operator[], which looks like a lookup but would
        // insert a default value (false, day 0, 0 visits) if an entry were
        // missing. Here enrol wrote them all, but a new map added later and
        // forgotten in enrol would be read as its default, silently.
        if (suspended_[id]) return "suspended";
        if (today > last_day_[id]) return "membership expired";
        if (visits_left_[id] == 0) return "no visits left";
        // The magic number at work: only a positive count is decremented,
        // so -1 ("unlimited") is never touched. Every reader of
        // visits_left_ has to remember that -1 is special.
        if (visits_left_[id] > 0) --visits_left_[id];
        visit_days_[id].push_back(today);  // creates the list on the first visit
        inside_.insert(id);
        return "admitted";
    }

    void check_out(int id) { inside_.erase(id); }
    // For an ID that was never enrolled, operator[] inserts a new entry into
    // suspended_ and no error is reported.
    void suspend(int id) { suspended_[id] = true; }

private:
    int capacity_;
    // Five maps that must all agree about which IDs exist (parallel maps).
    std::map<int, std::string> names_;
    std::map<int, gym::Day> last_day_;
    std::map<int, int> visits_left_;  // -1 means unlimited
    std::map<int, bool> suspended_;
    std::map<int, std::vector<gym::Day>> visit_days_;
    std::set<int> inside_;
};
// [/snippet:ask-style]

}  // namespace ask_style
