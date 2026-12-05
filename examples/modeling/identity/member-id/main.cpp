// MOD-03 example: one member, two snapshots, and an index keyed by ID.
//
// Ownership: main owns the map, which owns the members by value.
// Thread safety: single-threaded.
#include "ids.hpp"
#include "member.hpp"

#include <iostream>
#include <unordered_map>

using namespace lld::identity;

int main() {
    // [snippet:usage]
    // A hash table from ID to member. It can use MemberId as a key only
    // because of the std::hash<MemberId> specialization in ids.hpp.
    std::unordered_map<MemberId, Member> members;
    const MemberId ada_id{1042};
    // try_emplace(key, args...) builds the Member in place from the rest of
    // the arguments, as if by Member(ada_id, "Ada", PostalAddress{...}).
    members.try_emplace(ada_id, ada_id, "Ada", PostalAddress{"1 Mill Lane", "Oxbridge", "OX1"});

    // at() finds the entry by key, and throws std::out_of_range if there is
    // none. `before` is a separate Member, copied from the stored one.
    const Member before = members.at(ada_id);  // a copy: a snapshot of the details
    // This changes the stored member itself: at() returns a reference to it.
    // The braces build the new PostalAddress.
    members.at(ada_id).move_to({"9 River Road", "Oxbridge", "OX4"});
    // `after` is a reference, so it is the stored member, not another copy.
    // It stays valid while the entry is in the map; adding entries does not
    // invalidate references to elements of an unordered_map.
    const Member& after = members.at(ada_id);

    std::cout << std::boolalpha;  // print bools as true/false, not 1/0
    std::cout << "same member: " << same_member(before, after) << '\n';
    std::cout << "same details: " << same_details(before, after) << '\n';
    std::cout << "found by ID after moving: " << members.contains(MemberId{1042}) << '\n';
    std::cout << "MemberId{7} == MemberId{7}: " << (MemberId{7} == MemberId{7}) << '\n';
    // [/snippet:usage]
}
