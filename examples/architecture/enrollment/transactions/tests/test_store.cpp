#include <vector>

#include "in_transaction.hpp"
#include "lld_test.hpp"
#include "store.hpp"

namespace {

struct Numbers {
    std::vector<int> values;
};

}  // namespace

// [snippet:store-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, LLD_CHECK_EQ(actual, expected) if the two
// values differ, and LLD_CHECK_THROWS(expression, type) unless the
// expression throws that type. They come from the site's small test
// header, lld_test.hpp. The tables here are Numbers, a struct holding one
// std::vector<int>, so the tests are about transactions alone.

// Rollback by scope: the inner { } block ends, the transaction's
// destructor runs without a commit, and the change to the copy is lost.
LLD_TEST(a_transaction_destroyed_without_commit_changes_nothing) {
    store::Store<Numbers> store;
    {
        store::Transaction<Numbers> transaction{store};
        transaction.tables().values.push_back(1);  // changes the copy only
    }  // destroyed here: a rollback
    LLD_CHECK(store.committed().values.empty());
    LLD_CHECK_EQ(store.rollbacks(), 1);
}

// A forced failure keeps nothing, and is used up by that one commit: the
// next transaction commits normally.
LLD_TEST(a_failed_commit_keeps_nothing_and_the_next_one_works) {
    store::Store<Numbers> store;
    store.fail_next_commit();
    {
        store::Transaction<Numbers> transaction{store};
        transaction.tables().values = {1, 2, 3};
        LLD_CHECK_THROWS(transaction.commit(), store::Refused);
    }
    LLD_CHECK(store.committed().values.empty());
    store::Transaction<Numbers> transaction{store};
    transaction.tables().values = {4};
    transaction.commit();
    LLD_CHECK(store.committed().values == std::vector<int>{4});
}

// Two transactions begin from the same version (0). The first to commit
// moves the version to 1, so the second's commit sees a different version
// and throws Conflict instead of overwriting the first one's work.
LLD_TEST(the_second_of_two_overlapping_commits_is_refused) {
    store::Store<Numbers> store;
    store::Transaction<Numbers> first{store};
    store::Transaction<Numbers> second{store};
    first.tables().values.push_back(1);
    second.tables().values.push_back(2);
    first.commit();
    LLD_CHECK_THROWS(second.commit(), store::Conflict);
    LLD_CHECK(store.committed().values == std::vector<int>{1});  // the first is not lost
}

// The work counts its runs. On the first run only, another transaction
// commits {1} while this one's copy is still the empty one, so the work
// pushes 0 + 10 = 10 into a stale copy and its commit is a Conflict. The
// second run gets a fresh copy, {1}, pushes 1 + 10 = 11, and commits.
LLD_TEST(a_conflict_reruns_the_whole_work_on_fresh_tables) {
    store::Store<Numbers> store;
    int runs = 0;
    app::in_transaction(store, [&](Numbers& numbers) {
        if (++runs == 1) {  // ++runs first adds one, then compares
            // Another transaction commits while this one is working.
            store::Transaction<Numbers> other{store};
            other.tables().values.push_back(1);
            other.commit();
        }
        // The value depends on what the copy holds, so it shows which
        // tables the run saw. size() is unsigned; static_cast makes it int.
        numbers.values.push_back(static_cast<int>(numbers.values.size()) + 10);
        return app::Result{"done", true};
    });
    LLD_CHECK_EQ(runs, 2);
    LLD_CHECK(store.committed().values == (std::vector<int>{1, 11}));
}

// Every run is overtaken by another commit, so every commit conflicts.
// After the third, in_transaction rethrows the Conflict. The others'
// commits {1}, {1, 2}, {1, 2, 3} are kept; the work's zeros never are.
LLD_TEST(in_transaction_gives_up_after_its_attempts) {
    store::Store<Numbers> store;
    int runs = 0;
    const auto always_overtaken = [&](Numbers& numbers) {
        ++runs;
        store::Transaction<Numbers> other{store};  // commits first, every time
        other.tables().values.push_back(runs);
        other.commit();
        numbers.values.push_back(0);
        return app::Result{"done", true};
    };
    LLD_CHECK_THROWS(app::in_transaction(store, always_overtaken, 3), store::Conflict);
    LLD_CHECK_EQ(runs, 3);
    LLD_CHECK(store.committed().values == (std::vector<int>{1, 2, 3}));  // none of the work's zeros
}
// [/snippet:store-tests]
