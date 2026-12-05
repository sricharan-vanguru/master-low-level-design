// CPP-12 example: a member index that uses each container for one job.
//
// Ownership: MemberIndex owns its Members by value in a vector. The maps
// store positions in that vector, never references or pointers, so growing
// the vector cannot leave them dangling.
// Thread safety: none; one thread at a time, or external locking.
#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace lld::containers {

struct Member {
    std::string id;    // unique, for example "M-1001"
    std::string name;  // not unique
};

// [snippet:index]
// Holds the library's members and answers three questions quickly: who has
// this ID, whose name starts with this text, and who joined in what order.
// One container owns the members; the other two are indexes that store a
// member's position (0, 1, 2, ...) in that vector, not the member itself.
// Invariant: by_id_ and by_name_ hold exactly one entry per element of
// members_, and every stored position is a valid index into members_.
class MemberIndex {
public:
    // Adds a member. Returns false, and changes nothing, if the ID is taken.
    // Amortized O(1) for the vector, average O(1) for the hash map, and
    // O(log n) comparisons for the multimap. Takes the Member by value: the
    // index keeps its own Member, moved in from the parameter. If memory runs
    // out part-way, it undoes its changes and lets the exception through.
    bool add(Member member);

    // Average O(1). Returns nullptr if there is no such member. The pointer
    // is valid only until the next call to add(): add may move every member
    // to a new, bigger block of memory. It is a pointer rather than a
    // reference so that "not found" can be nullptr; `const` so the caller
    // can read the member but not change it behind the index's back.
    [[nodiscard]] const Member* find(const std::string& id) const;

    // Members whose name starts with prefix, in name order: O(log n + k)
    // comparisons for k results, plus copying the k members. Returns copies,
    // so the result stays valid whatever happens to the index later.
    // std::string_view is a read-only view of characters, so a caller can
    // pass "Ada" without a std::string being built for it.
    [[nodiscard]] std::vector<Member> names_starting_with(std::string_view prefix) const;

    // Members in the order they were added.
    [[nodiscard]] const std::vector<Member>& in_join_order() const noexcept { return members_; }

private:
    std::vector<Member> members_;                          // owns; insertion order
    // A hash table from ID to position: by_id_["M-1003"] would be 2 for the
    // third member added. No order, but finding one ID is average O(1).
    std::unordered_map<std::string, std::size_t> by_id_;  // id -> position
    // A sorted tree from name to position. multi: two members may share a
    // name. The third template argument, std::less<> (with empty brackets),
    // lets lookups compare a std::string key with a std::string_view
    // directly, instead of first copying the view into a std::string.
    std::multimap<std::string, std::size_t, std::less<>> by_name_;  // sorted
};
// [/snippet:index]

}  // namespace lld::containers
