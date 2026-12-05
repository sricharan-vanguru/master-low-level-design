#pragma once

#include <map>
#include <string>
#include <vector>

namespace inv {

using Sku = std::string;   // a stock-keeping unit: one kind of item

struct Line {
    Sku sku;
    int quantity;
};

// Where a record of every transfer is kept. record either writes the whole
// entry or throws having written nothing, for example when the store is
// unavailable. A written entry cannot be undone. record must not change
// any Warehouse.
class AuditSink {
public:
    virtual ~AuditSink() = default;
    virtual void record(const std::string& entry) = 0;
};

// [snippet:warehouse]
// One warehouse: a name, and how many of each item (sku) it holds. It can
// receive stock and send stock to another warehouse, recording each
// transfer in an audit store. The three send functions do the same job
// with different exception guarantees, so the page can compare them.
// Invariant: every count is at least zero.
class Warehouse {
public:
    // Takes the name by value and moves it into the member: one copy at
    // most, made by the caller. `explicit`: a plain string does not turn
    // into a Warehouse by accident.
    explicit Warehouse(std::string name) : name_(std::move(name)) {}

    // Copy-and-swap: copy first (may throw, changes nothing), then swap,
    // which cannot throw. One function serves copy and move assignment.
    // The move constructor is noexcept exactly when moving a std::string
    // and a std::map is; the tests check that with static_assert.
    // `= default`: the compiler writes these, copying (or moving) name_
    // and then stock_. Copying allocates, so it may throw std::bad_alloc.
    Warehouse(const Warehouse&) = default;
    Warehouse(Warehouse&&) = default;
    // `other` is a parameter taken by value, so the caller builds it
    // before this body runs: `a = b` copies b into it, and
    // `a = std::move(b)` moves b into it. If that copy throws, it throws
    // in the caller, before this function starts, and *this is untouched.
    // The body only swaps, which cannot throw, so the noexcept is true.
    // When the function returns, `other`, now holding the old contents,
    // is destroyed. Result: strong copy assignment, nothrow move.
    Warehouse& operator=(Warehouse other) noexcept {
        swap(*this, other);
        return *this;
    }
    // Exchanges the contents of two warehouses. Each member's swap only
    // trades the internal pointers and sizes: nothing is copied or
    // allocated, so it cannot throw (nothrow guarantee). A friend defined
    // inside the class is an ordinary function, not a member; a call
    // such as swap(a, b) finds it because its arguments are Warehouses.
    friend void swap(Warehouse& a, Warehouse& b) noexcept {
        a.name_.swap(b.name_);
        a.stock_.swap(b.stock_);
    }

    const std::string& name() const noexcept { return name_; }
    // How many of `sku` it holds; 0 for an item it has never had.
    int count(const Sku& sku) const noexcept;
    // All counts added up, in a long long so the sum of many ints fits.
    long long total() const noexcept;
    // Adds `quantity` of `sku`. Throws std::invalid_argument unless the
    // quantity is positive, std::overflow_error if the count would not
    // fit in an int, std::bad_alloc if memory runs out.
    void receive(const Sku& sku, int quantity);   // strong guarantee

    // Each sends every line to `to` and records it, or throws.
    // All three throw std::invalid_argument when `to` is this warehouse,
    // a quantity is not positive, or there is not enough of an item;
    // std::overflow_error when a count would not fit in an int;
    // std::bad_alloc when memory runs out; and whatever audit.record
    // throws. They differ in what is left behind when they throw.
    void send_line_by_line(Warehouse& to, const std::vector<Line>& lines,
                           AuditSink& audit);   // basic guarantee
    void send_by_copy(Warehouse& to, const std::vector<Line>& lines,
                      AuditSink& audit);   // strong guarantee
    void send(Warehouse& to, const std::vector<Line>& lines,
              AuditSink& audit);   // strong guarantee

    // Equal when the names match and both maps hold the same items with
    // the same counts (an entry kept at 0 still counts); the tests use it to
    // compare a warehouse with a copy taken before a failed transfer.
    friend bool operator==(const Warehouse&, const Warehouse&) = default;

private:
    // The last step of send: applies a transfer that has already been
    // checked and prepared, using only steps that cannot throw.
    void commit(Warehouse& to, const std::map<Sku, int>& wanted,
                std::map<Sku, int>& new_items) noexcept;

    std::string name_;
    std::map<Sku, int> stock_;  // sku to count, kept sorted by sku
};
// [/snippet:warehouse]

}  // namespace inv
