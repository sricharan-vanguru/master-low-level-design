// FLAWED EXAMPLE (MOD-03): an entity whose operator== compares every field,
// used to find "the same member". Compiled to show that it builds without
// warnings; never run as a test. Corrected in modeling/identity/member-id.
//
// Ownership: MemberList owns its members by value. Thread safety: none.
#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

// [snippet:flawed]
// FLAWED on purpose. A member record: an ID that identifies the member, plus
// two details that can change.
struct Member {
    int id;
    std::string name;
    std::string email;

    // Compares id, name, and email.
    // `= default` asks the compiler to write ==: it compares the fields in
    // the order they are declared, and is true only if all three are equal.
    friend bool operator==(const Member&, const Member&) = default;
};

class MemberList {
public:
    // Takes the member by value and moves it to the end of the vector.
    void add(Member member) { members_.push_back(std::move(member)); }

    // Saves an edited copy of a member back into the list.
    // The intent: replace the stored record for this member, or add it if
    // the member is new.
    void save(const Member& edited) {
        // std::find walks the vector from the start and stops at the first
        // element that is == edited, returning an iterator to it, or end()
        // if none is. The == it uses is Member's operator== above.
        const auto found = std::find(members_.begin(), members_.end(), edited);
        if (found != members_.end()) {
            // `*found` is the stored element; this copies `edited` over it.
            *found = edited;
        } else {
            // No stored element was == edited.
            members_.push_back(edited);  // "a new member"
        }
    }

    [[nodiscard]] std::size_t size() const { return members_.size(); }

private:
    std::vector<Member> members_;
};

int main() {
    MemberList list;
    list.add({1042, "Ada", "ada@example.org"});

    // `{1042, "Ada", "ada@example.org"}` fills the three fields in order.
    Member edited{1042, "Ada", "ada@example.org"};  // loaded into an edit form
    edited.email = "ada@lovelace.example";           // the member changes it
    // The question for the exercise: which branch of save() runs here?
    list.save(edited);

    // main's return value is the list's size, turned from std::size_t into
    // int, so the answer can be seen as the program's exit code.
    return static_cast<int>(list.size());  // how many members now?
}
// [/snippet:flawed]
