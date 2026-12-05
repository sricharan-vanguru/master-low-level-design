#include "reading_group.hpp"

#include <lld_test.hpp>

#include <memory>
#include <string>

using lld::smart::Reader;
using lld::smart::ReadingGroup;

// [snippet:tests]
// LLD_CHECK(condition) fails the test if the condition is false, and
// LLD_CHECK_EQ(actual, expected) fails it if the two values differ.
//
// While the group exists, the reader can reach it, and the reader's
// weak_ptr is not counted: the group's only owner is the local `group`.
LLD_TEST(reader_sees_the_group_while_it_exists) {
    auto group = std::make_shared<ReadingGroup>("Middlemarch");
    auto ada = std::make_shared<Reader>("Ada", group);
    group->add(ada);
    LLD_CHECK_EQ(ada->current_book(), std::string("Middlemarch"));
    // use_count() is the number of shared_ptr owners. It returns a long,
    // hence 1L, so both sides of the comparison have the same type.
    LLD_CHECK_EQ(group.use_count(), 1L);  // the reader does not add an owner
}

// Two weak_ptr "watchers" outlive the inner block. When the block ends,
// `ada` is destroyed (Ada's count 2 to 1), then `group` (count 1 to 0), so
// the group is destroyed, its vector with it, and Ada's count reaches 0.
// Both watchers then report expired: nothing leaked.
LLD_TEST(group_and_readers_are_destroyed_without_a_cycle) {
    std::weak_ptr<ReadingGroup> group_watch;
    std::weak_ptr<Reader> reader_watch;
    {
        auto group = std::make_shared<ReadingGroup>("Middlemarch");
        auto ada = std::make_shared<Reader>("Ada", group);
        group->add(ada);
        group_watch = group;  // observe without owning
        reader_watch = ada;
    }
    LLD_CHECK(group_watch.expired());
    LLD_CHECK(reader_watch.expired());
}

// `ada` is declared outside the block, so the reader outlives the group.
// The group is destroyed at the closing brace; current_book must notice
// that through lock() instead of reaching a destroyed object.
LLD_TEST(reader_held_elsewhere_outlives_the_group_safely) {
    std::shared_ptr<Reader> ada;
    {
        auto group = std::make_shared<ReadingGroup>("Middlemarch");
        ada = std::make_shared<Reader>("Ada", group);
        group->add(ada);
    }
    LLD_CHECK_EQ(ada->current_book(), std::string("(group closed)"));
}
// [/snippet:tests]
