#include "directory.hpp"

#include <lld_test.hpp>

#include <string>

using lld::ownership::label_or_guest;
using lld::ownership::LoanDesk;
using lld::ownership::Member;
using lld::ownership::MemberDirectory;

// [snippet:tests]
// LLD_TEST, LLD_CHECK, and LLD_CHECK_EQ come from the site's test header,
// lld_test.hpp (explained with the first lesson's tests).

// A second add with the same ID returns nullptr, and the first member is
// still there, unchanged.
LLD_TEST(add_rejects_duplicate_id) {
    MemberDirectory directory;
    LLD_CHECK(directory.add(1, "Ada") != nullptr);
    LLD_CHECK(directory.add(1, "Someone else") == nullptr);
    LLD_CHECK_EQ(directory.find(1)->name, std::string("Ada"));
}

// The promise in the header comment: keep a pointer to Ada, then add 98
// more members (IDs 2 to 99) and remove one. The pointer must still be
// the address find gives for ID 1, and still reach "Ada". With a
// std::vector instead of a std::map, the 98 adds would almost certainly
// move Ada to new memory and leave `ada` dangling.
LLD_TEST(pointers_stay_valid_when_other_members_change) {
    MemberDirectory directory;
    Member* ada = directory.add(1, "Ada");
    for (int id = 2; id < 100; ++id) directory.add(id, "Member");
    directory.remove(50);
    LLD_CHECK(ada == directory.find(1));  // std::map does not move elements
    LLD_CHECK_EQ(ada->name, std::string("Ada"));
}

// remove reports true the first time, after which find gives nullptr and
// a second remove of the same ID reports false.
LLD_TEST(find_returns_null_for_missing_or_removed_member) {
    MemberDirectory directory;
    directory.add(1, "Ada");
    LLD_CHECK(directory.remove(1));
    LLD_CHECK(directory.find(1) == nullptr);
    LLD_CHECK(!directory.remove(1));
}

// The desk borrows the directory rather than copying it, so a member
// added to the directory after the desk was built is visible to the desk.
LLD_TEST(desk_sees_changes_made_through_the_directory) {
    MemberDirectory directory;
    const LoanDesk desk(directory);
    LLD_CHECK_EQ(desk.greet(1), std::string("no member 1"));
    directory.add(1, "Ada");
    LLD_CHECK_EQ(desk.greet(1), std::string("hello, Ada"));
}

// Both cases of a nullable parameter: nullptr, and the address of a real
// Member (`&ada`).
LLD_TEST(nullable_parameter_handles_null) {
    LLD_CHECK_EQ(label_or_guest(nullptr), std::string("guest"));
    const Member ada{1, "Ada"};
    LLD_CHECK_EQ(label_or_guest(&ada), std::string("#1 Ada"));
}
// [/snippet:tests]
