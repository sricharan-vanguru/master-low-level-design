#pragma once

#include <string>

#include "store.hpp"

namespace app {

// [snippet:in-transaction]
// What one run of a use case's work hands back: the text for the caller,
// and whether the work changed the tables. A refusal such as
// "no_such_course" is a Result with changed == false, not an exception.
struct Result {
    std::string reply;
    bool changed = false;  // whether there is anything to commit
};

// The one place that begins, commits, and retries. The work runs on the
// transaction's tables and says whether it changed anything; if not,
// nothing is committed. A Conflict reruns the whole work on fresh
// tables, up to `attempts` times, because the work's decisions were made
// on data that is now out of date. Any other exception propagates, after
// the transaction's destructor has rolled back.
// `Work` is a template parameter, so any callable fits: in practice a
// lambda that takes `Tables&` and returns a Result. Because the work may
// run up to `attempts` times, it must only change the tables it is given;
// an email sent or a call made from inside it would happen once per run.
template <typename Tables, typename Work>
Result in_transaction(store::Store<Tables>& store, Work work, int attempts = 3) {
    // A loop with no condition: it ends only by `return` or by a throw.
    for (int attempt = 1;; ++attempt) {
        // Begin: a fresh copy of the committed tables on every attempt, so
        // a rerun sees whatever the conflicting commit changed.
        store::Transaction<Tables> transaction{store};
        Result result = work(transaction.tables());
        // Nothing changed (a refusal, or a read): return without
        // committing. The destructor then drops the copy and counts a
        // rollback. (If the work itself throws, the exception leaves at
        // the line above, and the destructor rolls back on the way out.)
        if (!result.changed) return result;
        try {
            transaction.commit();
            return result;  // kept; the destructor sees committed_ and counts nothing
        } catch (const store::Conflict&) {
            // Out of attempts: `throw;` rethrows this same Conflict to
            // the caller. Otherwise fall through to the end of the loop
            // body, where `transaction` is destroyed (a rollback), and
            // go round again with a new copy.
            if (attempt >= attempts) throw;
        }
        // Refused, and anything else, is not caught here: it leaves the
        // function, and the destructor rolls back on the way out.
    }
}
// [/snippet:in-transaction]

}  // namespace app
