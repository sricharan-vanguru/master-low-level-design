#include "reading_list.hpp"

#include <lld_test.hpp>

using lld::orientation::ReadingList;

LLD_TEST(adds_new_title) {
    ReadingList list;
    LLD_CHECK(list.add("Refactoring"));
    LLD_CHECK(list.contains("Refactoring"));
    LLD_CHECK_EQ(list.size(), std::size_t{1});
}

LLD_TEST(rejects_duplicate_without_changing_state) {
    ReadingList list;
    list.add("Refactoring");
    LLD_CHECK(!list.add("Refactoring"));
    LLD_CHECK_EQ(list.size(), std::size_t{1});
}

LLD_TEST(rejects_empty_title) {
    ReadingList list;
    LLD_CHECK(!list.add(""));
    LLD_CHECK_EQ(list.size(), std::size_t{0});
}
