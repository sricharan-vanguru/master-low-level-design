#include "warehouse.hpp"

#include <limits>
#include <stdexcept>
#include <utility>

namespace inv {

namespace {

// a + b, or an exception if the result would not fit in an int.
// Used with a count (zero or more) and a positive quantity. It asks
// "is `b` more than the room left above `a`?" before adding, because once an
// int has overflowed it is too late: the behaviour is undefined.
int add_checked(int a, int b) {
    if (b > std::numeric_limits<int>::max() - a) throw std::overflow_error("count too large");
    return a + b;
}

// Throws std::invalid_argument unless the line asks for at least one item.
void check_line(const Line& line) {
    if (line.quantity <= 0) throw std::invalid_argument("a quantity must be positive");
}

// The audit text, for example "North -> South: 3 bolt 4 nut". Building
// the string allocates, so it may throw std::bad_alloc.
std::string describe(const Warehouse& from, const Warehouse& to,
                     const std::vector<Line>& lines) {
    std::string entry = from.name() + " -> " + to.name() + ":";
    for (const Line& line : lines) entry += " " + std::to_string(line.quantity) + " " + line.sku;
    return entry;
}

}  // namespace

int Warehouse::count(const Sku& sku) const noexcept {
    const auto found = stock_.find(sku);
    return found == stock_.end() ? 0 : found->second;
}

long long Warehouse::total() const noexcept {
    long long sum = 0;
    for (const auto& [sku, quantity] : stock_) sum += quantity;
    return sum;
}

// Strong guarantee: check and compute first, changing nothing. The map
// write is the only change; operator[] either adds the entry or throws
// leaving the map as it was, and assigning an int cannot throw.
void Warehouse::receive(const Sku& sku, int quantity) {
    check_line(Line{sku, quantity});
    const int updated = add_checked(count(sku), quantity);
    stock_[sku] = updated;   // the only change; if it throws, nothing changed
}

// [snippet:line-by-line]
// Moves the lines one at a time, then records the transfer.
// Basic guarantee. Each line is all or nothing: the checks come first,
// the one allocation either works or changes nothing, the overflow check
// after it can throw only before any count changes, and the subtraction
// cannot throw. But the loop is not all or nothing: if line two fails,
// line one has already moved and stays moved, and if the audit fails,
// everything has moved with no record. Both warehouses are always valid
// (no negative count) and their combined total is kept; that is all.
void Warehouse::send_line_by_line(Warehouse& to, const std::vector<Line>& lines,
                                  AuditSink& audit) {
    // &to is the address of the other warehouse and `this` the address of
    // this one: equal means the caller passed the same warehouse twice.
    if (&to == this) throw std::invalid_argument("cannot send to the same warehouse");
    for (const Line& line : lines) {
        check_line(line);
        if (count(line.sku) < line.quantity) throw std::invalid_argument("not enough " + line.sku);
        // operator[] gives a reference to `to`'s count for this item,
        // first adding an entry of 0 if there is none. Adding allocates;
        // if that throws, the map is unchanged.
        int& there = to.stock_[line.sku];   // may throw; nothing changed yet
        // If add_checked throws, the assignment never happens and `there`
        // keeps its old value. (A new entry of 0 cannot overflow, so a
        // failure here never leaves an extra 0 entry behind.)
        there = add_checked(there, line.quantity);
        // Cannot throw. The item is present in this warehouse, because a
        // missing item counts 0 and the check above needed at least
        // line.quantity, which is positive; so find never returns end().
        stock_.find(line.sku)->second -= line.quantity;
    }
    // describe may throw std::bad_alloc, and record may throw: either way
    // every line has already moved.
    audit.record(describe(*this, to, lines));   // too late to undo the moves
}
// [/snippet:line-by-line]

// [snippet:by-copy]
// Strong guarantee, by copy-and-swap: run the basic version on copies of
// both warehouses, then swap the finished copies in.
//   - Everything that can throw (the two copies, every line, describe, and
//     the audit) happens before the real warehouses change.
//   - The audit is the last thing send_line_by_line does, so once it has
//     written a record, nothing after it can throw.
//   - The two swaps cannot throw.
// If anything throws, the copies are destroyed on the way out and the
// real warehouses were never touched. The price: both warehouses are
// copied in full, however small the transfer.
void Warehouse::send_by_copy(Warehouse& to, const std::vector<Line>& lines, AuditSink& audit) {
    if (&to == this) throw std::invalid_argument("cannot send to the same warehouse");
    Warehouse from_copy = *this;   // may throw: nothing changed
    Warehouse to_copy = to;        // may throw too: from_copy is destroyed, nothing changed
    from_copy.send_line_by_line(to_copy, lines, audit);   // may throw: only copies changed
    // Now the transfer is complete, and recorded, on the copies. Swapping
    // puts the new contents in *this and `to`, and leaves the old
    // contents in the copies, which are destroyed when the function ends.
    swap(*this, from_copy);   // cannot throw
    swap(to, to_copy);
}
// [/snippet:by-copy]

// [snippet:send]
// Strong guarantee, by prepare, record, commit, without copying the
// warehouses. Steps 1 and 2 may throw but change only local objects;
// step 3 is the one step that cannot be undone, and it either works or
// throws having written nothing; step 4 cannot throw. So when send
// throws, both warehouses are exactly as they were and nothing was
// recorded. This relies on the AuditSink rules: record is all or
// nothing, and does not change any Warehouse.
void Warehouse::send(Warehouse& to, const std::vector<Line>& lines, AuditSink& audit) {
    if (&to == this) throw std::invalid_argument("cannot send to the same warehouse");

    // 1. Check everything, changing nothing. Lines for the same item add up.
    std::map<Sku, int> wanted;  // item to the total asked for, over all lines
    for (const Line& line : lines) {
        check_line(line);
        // A reference to this item's running total, which starts at 0 the
        // first time the item is seen.
        int& sum = wanted[line.sku];
        sum = add_checked(sum, line.quantity);
    }
    // `const auto& [sku, quantity]` names the two halves of each map
    // element (a structured binding).
    for (const auto& [sku, quantity] : wanted) {
        if (count(sku) < quantity) throw std::invalid_argument("not enough " + sku);
        // Only the check matters; the sum itself is thrown away. After
        // this loop, every subtraction and addition in commit is known to
        // be safe.
        add_checked(to.count(sku), quantity);   // throws if it would not fit
    }

    // 2. Do every step that may throw on objects nobody else can see.
    // The only allocations `to` will need are entries for items it does
    // not have yet. Make them now, each with a count of 0, in a map of our
    // own: if one fails, this local map is destroyed and `to` never knew.
    std::map<Sku, int> new_items;   // a node for each item `to` lacks
    for (const auto& [sku, quantity] : wanted) {
        if (!to.stock_.contains(sku)) new_items.emplace(sku, 0);
    }
    // The record's text is built now too, because building it allocates.
    const std::string entry = describe(*this, to, lines);

    // 3. The one step that cannot be undone. If it throws, nothing changed.
    audit.record(entry);

    // 4. Change the real objects using only steps that cannot throw.
    commit(to, wanted, new_items);
}

// Nothrow guarantee, and it must be: it runs after the record is written,
// when a failure could no longer be undone. If something in here did
// throw, noexcept would stop the program with std::terminate rather than
// leave half a transfer.
void Warehouse::commit(Warehouse& to, const std::map<Sku, int>& wanted,
                       std::map<Sku, int>& new_items) noexcept {
    // merge relinks each node of new_items into to.stock_ (none of those
    // items is in `to`, by step 2), leaving new_items empty. No copying,
    // no allocation; it could only throw if comparing two keys threw,
    // and comparing std::string keys does not. That is why new_items is
    // passed as a non-const reference: its nodes are taken out of it.
    to.stock_.merge(new_items);   // moves the prepared nodes; allocates nothing
    for (const auto& [sku, quantity] : wanted) {
        stock_.find(sku)->second -= quantity;     // present: checked in step 1
        to.stock_.find(sku)->second += quantity;  // present: merged above
    }
}
// [/snippet:send]

}  // namespace inv
