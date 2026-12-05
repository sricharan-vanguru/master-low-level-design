// CPP-12 example: MemberIndex implementation.
//
// Ownership and thread safety: see member_index.hpp.
#include "member_index.hpp"

#include <utility>

namespace lld::containers {

// [snippet:index-impl]
// Three steps, one per container: store the member, then index it by ID, then
// by name. A step can fail only by throwing, for example when memory runs
// out. If push_back throws, the vector is left as it was, so nothing needs
// undoing; each map insert is wrapped in a try block that undoes the steps
// before it.
bool MemberIndex::add(Member member) {
    // count is 0 or 1 in a map with unique keys: 1 means the ID is taken.
    // Returning here, before any change, is what "changes nothing" means.
    if (by_id_.count(member.id) != 0) return false;

    // The new member will be the last element, so its position is the
    // current size: 0 for the first member, 1 for the second, and so on.
    const std::size_t position = members_.size();
    members_.push_back(std::move(member));  // may reallocate: positions survive
    // A reference to the member just stored. Safe to use below: members_ is
    // not changed again until pop_back, and pop_back is the last use.
    const Member& added = members_.back();
    // If an insert below throws, undo what came before it, so the
    // invariant still holds.
    try {
        // emplace builds the map entry {ID, position} in place. The ID string
        // is copied into the map as its key.
        by_id_.emplace(added.id, position);
        try {
            by_name_.emplace(added.name, position);
        } catch (...) {
            // catch (...) catches any exception. The name insert failed, so
            // remove the ID entry, then `throw;` re-throws the same
            // exception to the outer catch.
            by_id_.erase(added.id);
            throw;
        }
    } catch (...) {
        // Reached if either insert failed: remove the member from the vector
        // too, and pass the exception on to add's caller.
        members_.pop_back();
        throw;
    }
    return true;
}

const Member* MemberIndex::find(const std::string& id) const {
    // find returns an iterator: either the entry for id, or end() for "no
    // such key". (Unlike by_id_[id], it never inserts anything.)
    const auto found = by_id_.find(id);
    if (found == by_id_.end()) return nullptr;
    // found->first is the key (the ID), found->second the stored position.
    // & takes the address of that element of the vector.
    return &members_[found->second];
}

std::vector<Member> MemberIndex::names_starting_with(std::string_view prefix) const {
    std::vector<Member> result;
    // lower_bound finds the first name not less than prefix in O(log n);
    // names with the prefix follow it in sorted order.
    for (auto it = by_name_.lower_bound(prefix); it != by_name_.end(); ++it) {
        // Compare the first prefix.size() characters of this name with the
        // prefix. (substr on a name shorter than the prefix just gives the
        // whole name, which then does not match.) The names are sorted, so
        // the first one that does not match means no later one will: stop.
        if (std::string_view(it->first).substr(0, prefix.size()) != prefix) break;
        result.push_back(members_[it->second]);  // a copy of the member
    }
    return result;
}
// [/snippet:index-impl]

}  // namespace lld::containers
