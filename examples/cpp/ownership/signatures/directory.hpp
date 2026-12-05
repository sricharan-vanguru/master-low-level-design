// CPP-05 example: reading ownership from signatures.
//
// Ownership: MemberDirectory owns every Member it stores (by value, in a
// std::map). References and pointers it returns are non-owning; they stay
// valid until that member is removed or the directory is destroyed (std::map
// does not move its elements when others are added or removed).
// LoanDesk does not own the directory it uses; the directory must outlive it.
// Thread safety: none.
#pragma once

#include <map>
#include <string>
#include <utility>

namespace lld::ownership {

// [snippet:member]
// One library member: an ID number and a name. Plain data with no rule
// linking the two, so a struct with public members.
struct Member {
    int id = 0;
    std::string name;
};
// [/snippet:member]

// [snippet:directory]
// The owner of every Member: they live inside it, by value. Other code
// gets pointers that let it look at (observe) a member, but never own it.
class MemberDirectory {
public:
    // Stores a new member and returns a non-owning pointer to it, or
    // nullptr (storing nothing) if the ID is taken.
    // `name` is taken by value because the directory keeps it (a sink
    // parameter); it is moved into the stored Member.
    Member* add(int id, std::string name);

    // Nullable, non-owning observers: nullptr means "no such member".
    // Two versions with the same name (an overload). C++ picks one by the
    // directory you call it on: on a const directory, the const version,
    // which gives read-only access; otherwise the second, which lets the
    // caller change the member through the pointer.
    [[nodiscard]] const Member* find(int id) const;
    [[nodiscard]] Member* find(int id);

    // Destroys the member; pointers to it dangle afterwards.
    // erase(id) removes the entry with that key and returns how many it
    // removed: 1 if the ID was there, 0 if not. So the result is true
    // exactly when a member was removed.
    bool remove(int id) { return members_.erase(id) == 1; }

private:
    // A std::map keeps (key, value) pairs sorted by key, here ID to Member.
    // Each key appears at most once, and an element stays at the same
    // address until it is erased, which is what keeps find's pointers valid.
    std::map<int, Member> members_;  // owns the members
};
// [/snippet:directory]

// [snippet:desk]
// Uses a directory it does not own. Taking a reference in the constructor
// says "must not be null"; storing a pointer keeps LoanDesk assignable.
class LoanDesk {
public:
    // `&directory` takes the address of the caller's directory and stores
    // it. The desk now points at that directory; nothing is copied, and
    // the desk will never delete it.
    explicit LoanDesk(MemberDirectory& directory) : directory_(&directory) {}

    // Returns the greeting for a member, or an explanation if absent.
    [[nodiscard]] std::string greet(int member_id) const;

private:
    // The type alone would allow null; the constructor is what guarantees
    // it is not. The directory must outlive the desk: nothing checks that.
    MemberDirectory* directory_;  // non-owning, never null
};
// [/snippet:desk]

// [snippet:functions]
// Declarations only: the bodies are in directory.cpp. Read each
// parameter type as a promise about ownership.
//
// Borrows for reading; the caller keeps ownership; never null.
// Returns text such as "#2 Grace H.".
std::string label(const Member& member);

// Borrows for modifying; never null. Takes the new name by value (a sink).
void rename(Member& member, std::string new_name);

// Accepts "maybe a member": the pointer may be null. Does not keep it.
// Returns the member's label, or "guest" when given nullptr.
std::string label_or_guest(const Member* member);

// Creates a new Member and gives it to the caller, who then owns it.
// Returned by value: the caller receives the object itself, named
// "Guest <id>", not a pointer to something someone else owns.
Member make_guest(int id);
// [/snippet:functions]

}  // namespace lld::ownership
