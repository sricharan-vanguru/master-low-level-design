#include "directory.hpp"

#include <string>
#include <utility>

namespace lld::ownership {

// [snippet:directory-impl]
// try_emplace(key, value) inserts the pair only if the key is not already
// in the map. It returns two things, which `auto [it, inserted]` (a
// structured binding) unpacks into two names:
// - `it`, an iterator to the entry with that key: the new one, or the one
//   that was already there;
// - `inserted`, true if a new entry was added, false if the ID was taken.
// The Member{id, std::move(name)} argument is built before the call; if
// the ID was taken it is simply thrown away, and the map is unchanged.
// A map entry is a pair: it->first is the key (the ID), it->second is the
// Member. `&it->second` is the address of the stored Member, the pointer
// handed back to the caller.
Member* MemberDirectory::add(int id, std::string name) {
    auto [it, inserted] = members_.try_emplace(id, Member{id, std::move(name)});
    return inserted ? &it->second : nullptr;
}

// members_.find(id) returns an iterator to the entry with that key, or
// members_.end(), a "one past the last" position that means "not found".
// `?:` turns that into the pointer answer: nullptr, or the Member's address.
// In this const version the map is const, so the result can only be a
// pointer to const.
const Member* MemberDirectory::find(int id) const {
    auto it = members_.find(id);
    return it == members_.end() ? nullptr : &it->second;
}

// The same search on a non-const directory, so the pointer allows changes.
Member* MemberDirectory::find(int id) {
    auto it = members_.find(id);
    return it == members_.end() ? nullptr : &it->second;
}
// [/snippet:directory-impl]

std::string LoanDesk::greet(int member_id) const {
    const Member* member = directory_->find(member_id);
    if (member == nullptr) return "no member " + std::to_string(member_id);
    return "hello, " + member->name;
}

std::string label(const Member& member) {
    return "#" + std::to_string(member.id) + " " + member.name;
}

void rename(Member& member, std::string new_name) { member.name = std::move(new_name); }

std::string label_or_guest(const Member* member) {
    return member != nullptr ? label(*member) : "guest";
}

Member make_guest(int id) { return Member{id, "Guest " + std::to_string(id)}; }

}  // namespace lld::ownership
