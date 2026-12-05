#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <vector>

// [snippet:member]
// One club member, as it is stored once an import has accepted it. A plain
// struct: three public fields and no rules of its own. The checks (a name,
// an '@' in the email, a unique id) live in the import, not here. The
// strings are owned copies, so a stored Member never points into the
// input text it was read from.
struct Member {
    int id;
    std::string name;
    std::string email;
};

// Members by id. Ids are unique. This is where an import puts the members
// it accepts. `final` means no class can inherit from it.
class MemberDirectory final {
public:
    // True if a member with this id is already stored.
    bool contains(int id) const;
    // Stores the member. Takes it by value, so the caller can std::move a
    // Member in and no extra copy of its strings is made.
    // Throws std::invalid_argument if a member with that id exists, and then
    // stores nothing.
    void add(Member member);
    std::size_t size() const;
    // Read-only access to every member. Returns a reference, not a copy, so
    // it stays valid only while the directory exists.
    const std::map<int, Member>& members() const;

private:
    // std::map keeps its entries sorted by key, so members come out in id
    // order, and looking an id up is fast (logarithmic in the size).
    std::map<int, Member> members_;
};

// One record the import refused, and why.
struct Rejection {
    std::size_t record;  // 1-based position in the input
    std::string reason;
};

// What one import did: how many members it stored, and the records it
// refused, in input order. A refused record is reported here, not thrown,
// so one bad record does not stop the others from being imported.
struct ImportReport {
    int imported = 0;
    std::vector<Rejection> rejected;
};
// [/snippet:member]
