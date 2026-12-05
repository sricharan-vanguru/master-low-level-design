// MOD-03 tests: values are equal by value, entities are the same by ID, and
// strong ID types do not mix.
#include "ids.hpp"
#include "member.hpp"

#include <lld_test.hpp>

#include <concepts>
#include <functional>
#include <set>
#include <unordered_set>

using namespace lld::identity;

// [snippet:tests]
// Compile-time checks: IDs do not convert to and from each other or int.
// static_assert(condition) stops the build if the condition is false, so
// these test the types themselves before any test runs.
// std::convertible_to<From, To> is a C++20 concept: true if a From converts
// to a To without being asked. std::equality_comparable_with<A, B> is true
// if `a == b` compiles for an A and a B; std::equality_comparable<T> is true
// if two T values can be compared with ==. The `!` means each must be false.
static_assert(!std::convertible_to<int, MemberId>);
static_assert(!std::convertible_to<CopyId, MemberId>);
static_assert(!std::equality_comparable_with<MemberId, CopyId>);
static_assert(!std::equality_comparable<Member>);  // on purpose: no ==

// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure if
// the condition is false; LLD_CHECK_EQ(actual, expected) does the same for
// `actual == expected` and prints both values when they differ. They come
// from the site's small test header, lld_test.hpp.
//
// Equal IDs are equal, ordered, and hash to the same number. Both kinds of
// set keep one copy of each value, so three IDs with one repeated leave two.
LLD_TEST(ids_compare_and_hash_by_value) {
    LLD_CHECK(MemberId{5} == MemberId{5});
    LLD_CHECK(MemberId{5} != MemberId{6});
    LLD_CHECK(MemberId{5} < MemberId{6});
    LLD_CHECK(std::hash<MemberId>{}(MemberId{5}) == std::hash<MemberId>{}(MemberId{5}));
    const std::unordered_set<MemberId> hashed{MemberId{1}, MemberId{2}, MemberId{1}};
    const std::set<MemberId> ordered{MemberId{2}, MemberId{1}, MemberId{2}};
    LLD_CHECK_EQ(hashed.size(), std::size_t{2});
    LLD_CHECK_EQ(ordered.size(), std::size_t{2});
}

// A value: a copy is equal to the original; change one part and it is not.
LLD_TEST(addresses_are_equal_by_value) {
    const PostalAddress a{"1 Mill Lane", "Oxbridge", "OX1"};
    PostalAddress b = a;
    LLD_CHECK(a == b);
    b.postcode = "OX2";
    LLD_CHECK(a != b);
}

// Identity survives change: after a rename, the copy taken before is still
// the same member, with different details.
LLD_TEST(a_member_stays_the_same_member_when_details_change) {
    Member member(MemberId{1}, "Ada", {"1 Mill Lane", "Oxbridge", "OX1"});
    const Member snapshot = member;  // a copy of the member as it is now
    member.rename("Ada Lovelace");
    LLD_CHECK(same_member(member, snapshot));
    LLD_CHECK(!same_details(member, snapshot));
}

// The other direction: equal details do not make two members one member.
LLD_TEST(different_members_with_the_same_details_are_different) {
    const PostalAddress home{"1 Mill Lane", "Oxbridge", "OX1"};
    const Member first(MemberId{1}, "Sam Lee", home);
    const Member second(MemberId{2}, "Sam Lee", home);  // two people, same name and home
    LLD_CHECK(!same_member(first, second));
    LLD_CHECK(same_details(first, second));
}
// [/snippet:tests]
