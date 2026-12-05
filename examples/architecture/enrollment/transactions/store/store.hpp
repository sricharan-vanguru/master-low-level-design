#pragma once

#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace store {

// Thrown by commit when another transaction committed after this one began.
class Conflict : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Thrown by commit when the store cannot keep the changes, as a full disk
// or a lost connection would make a real store do.
class Refused : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

template <typename Tables>
class Transaction;

// [snippet:store]
// An in-memory store holding one set of tables. Only a Transaction can
// change them, so every change is committed whole or not at all.
// `Tables` is a template parameter: any struct of containers works, such
// as the enrollment tables, billing's tables, or a plain list of numbers
// in the tests. Store<EnrollmentTables> and Store<BillingTables> are two
// separate stores that share this code but no data.
// Readers get committed(), a const reference to the tables as of the
// last commit; nothing a reader does can change them.
template <typename Tables>
class Store {
public:
    // Checked when the program is compiled: moving one Tables over
    // another must be noexcept (unable to throw). Commit's last step is such a
    // move, and this is what lets it promise that, once it starts
    // changing the store, nothing can throw and leave half a commit.
    static_assert(std::is_nothrow_move_assignable_v<Tables>, "a commit must not fail halfway");

    Store() = default;
    Store(const Store&) = delete;  // a copy would be a second, diverging store
    Store& operator=(const Store&) = delete;

    const Tables& committed() const { return tables_; }
    int commits() const { return commits_; }
    int rollbacks() const { return rollbacks_; }

    // Makes the next commit fail, as a full disk or a lost connection
    // would. For the demonstration and the tests. It is a one-shot flag:
    // the commit that sees it clears it, so only one commit fails.
    void fail_next_commit() { fail_next_commit_ = true; }

private:
    // `friend` lets Transaction, and only Transaction, read and replace
    // these private members. That is how "only a transaction can change
    // the tables" is enforced: the store itself has no public setter.
    friend class Transaction<Tables>;
    Tables tables_;  // the committed tables, the only copy readers see
    // Counts commits. A transaction remembers the value it began with; if
    // it has changed by commit time, someone else committed in between.
    std::uint64_t version_ = 0;
    bool fail_next_commit_ = false;
    int commits_ = 0;    // statistics for the demonstration only
    int rollbacks_ = 0;  // transactions that ended without a commit
};
// [/snippet:store]

// [snippet:transaction]
// RAII: beginning is construction, and rollback is destruction without a
// commit. The transaction works on a private copy of the tables, so the
// store never sees a half-made change; dropping the copy is the rollback.
// Use: make one as a local variable, change tables(), call commit(). If
// the function leaves by return or by exception before commit() has
// finished, the destructor runs and the store keeps its old tables.
template <typename Tables>
class Transaction {
public:
    // Begins: copies every committed table into working_ (a full copy,
    // so this costs time in proportion to all the stored data) and notes
    // the store's version. The store must outlive the transaction,
    // because store_ is a plain pointer to it.
    explicit Transaction(Store<Tables>& store)
        : store_{&store}, working_{store.tables_}, base_version_{store.version_} {}
    // Ends. There is nothing to undo: the store was never touched, and
    // working_ is destroyed with the transaction. Only the counter
    // changes, so the demonstration can show how many rollbacks there
    // were. A transaction that changed nothing and was never committed
    // counts as a rollback too.
    ~Transaction() {
        if (!committed_) ++store_->rollbacks_;
    }
    // No copies, and so no moves either (declaring the copy operations
    // stops the compiler from providing moves): two objects for one
    // transaction could commit twice.
    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;

    // The private copy, for the use case to read and change freely.
    Tables& tables() { return working_; }

    // Throws Conflict if another transaction committed since this one
    // began, or Refused if the store cannot keep the changes. Either way,
    // nothing is kept.
    // Every check comes before the first change, so a throw from any of
    // the three `if`s leaves the committed tables and the version exactly
    // as they were (Refused has also cleared the one-shot failure flag).
    // After Conflict or Refused the transaction is still uncommitted, so
    // its destructor will count a rollback.
    void commit() {
        // Calling commit twice is a programming error, not a store failure.
        if (committed_) throw std::logic_error{"the transaction is already committed"};
        // The version moved on: another transaction committed after this
        // one began, and this copy was made from tables that are now out
        // of date. Keeping it would silently throw the other's work away.
        if (store_->version_ != base_version_) throw Conflict{"another transaction committed first"};
        // std::exchange sets the flag to false and returns its old value,
        // in one step: if a failure was requested, it happens now, once.
        if (std::exchange(store_->fail_next_commit_, false)) {
            throw Refused{"the store refused the commit"};
        }
        // Nothing from here on can throw.
        // The copy replaces the committed tables. std::move hands over the
        // copy's contents instead of copying them again; the static_assert
        // in Store guarantees this move is noexcept. working_ is left in
        // a moved-from state, and is never read again.
        store_->tables_ = std::move(working_);
        ++store_->version_;  // any other open transaction will now conflict
        ++store_->commits_;
        committed_ = true;   // so the destructor does not count a rollback
    }

private:
    Store<Tables>* store_;  // non-owning; the store must outlive this
    Tables working_;        // the private copy every change is made to
    std::uint64_t base_version_;  // the store's version when this began
    bool committed_ = false;
};
// [/snippet:transaction]

}  // namespace store
