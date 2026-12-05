// CPP-12 tests: lookups stay correct as the vector grows, prefix search is
// ordered and exact, and the waitlist keeps arrival order without
// duplicates.
#include "member_index.hpp"
#include "waitlist.hpp"

#include <lld_test.hpp>

#include <string>

using lld::containers::Member;
using lld::containers::MemberIndex;
using lld::containers::Waitlist;

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) records one if
// the two differ and prints both. They come from lld_test.hpp.

// Adds members M-0 to M-999, so the vector has to move its members to a
// bigger block many times. If the maps stored pointers, they would now
// point into freed memory; because they store positions, the first and
// last members are still found, and an ID never added is not.
LLD_TEST(lookups_survive_many_reallocations) {
    MemberIndex index;
    for (int i = 0; i < 1000; ++i) {
        // std::to_string(7) is "7", so this adds {"M-7", "Member 7"}, etc.
        LLD_CHECK(index.add({"M-" + std::to_string(i), "Member " + std::to_string(i)}));
    }
    // The vector has reallocated many times; positions are still right.
    // Both pointers are taken after the last add, so they are valid.
    const Member* first = index.find("M-0");
    const Member* last = index.find("M-999");
    // Checked before the two lines below dereference them with ->, so a
    // missing member is reported clearly. LLD_CHECK does not stop the test,
    // though: if a pointer were null, the next line would still use it.
    LLD_CHECK(first != nullptr && last != nullptr);
    LLD_CHECK_EQ(first->name, std::string("Member 0"));
    LLD_CHECK_EQ(last->name, std::string("Member 999"));
    LLD_CHECK(index.find("M-1000") == nullptr);
}

// Sorted, the names are Ad, Ada (M-1), Ada (M-4), Adams. Searching "Ada"
// starts at the first Ada, so "Ad" (shorter, and sorted before it) is not
// included, and returns the three names that start with "Ada", in name
// order, whatever order they were added in.
LLD_TEST(prefix_search_is_sorted_and_exact) {
    MemberIndex index;
    index.add({"M-3", "Adams"});
    index.add({"M-1", "Ada"});
    index.add({"M-2", "Ad"});
    index.add({"M-4", "Ada"});  // duplicate names are allowed
    const auto found = index.names_starting_with("Ada");
    LLD_CHECK_EQ(found.size(), std::size_t{3});
    LLD_CHECK_EQ(found[0].name, std::string("Ada"));
    LLD_CHECK_EQ(found[2].name, std::string("Adams"));
    LLD_CHECK(index.names_starting_with("Zed").empty());
}

// A refused add must leave all three containers as they were: still one
// member, and the name "Grace" never reached the name index.
LLD_TEST(duplicate_ids_change_nothing) {
    MemberIndex index;
    LLD_CHECK(index.add({"M-1", "Ada"}));
    LLD_CHECK(!index.add({"M-1", "Grace"}));
    LLD_CHECK_EQ(index.in_join_order().size(), std::size_t{1});
    LLD_CHECK(index.names_starting_with("Grace").empty());
}

// M-2 then M-1 join; M-2's second join is refused. They leave in arrival
// order. Once M-2 has left, it may join again, at the back. Comparing
// next() with "M-2" is true only if the optional holds exactly "M-2".
LLD_TEST(waitlist_is_first_come_first_served_without_duplicates) {
    Waitlist waitlist;
    LLD_CHECK(waitlist.join("M-2"));
    LLD_CHECK(waitlist.join("M-1"));
    LLD_CHECK(!waitlist.join("M-2"));
    LLD_CHECK_EQ(waitlist.size(), std::size_t{2});
    LLD_CHECK(waitlist.next() == "M-2");
    LLD_CHECK(!waitlist.is_waiting("M-2"));
    LLD_CHECK(waitlist.join("M-2"));  // may join again after leaving
    LLD_CHECK(waitlist.next() == "M-1");
    LLD_CHECK(waitlist.next() == "M-2");
    LLD_CHECK(!waitlist.next().has_value());
}
// [/snippet:tests]
