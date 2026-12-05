#pragma once

// A bounded blocking queue, written so that its tests can be
// deterministic. Two choices make that possible: the condition variable
// is a template parameter, so a test in one thread can decide what
// happens while a thread waits; and the queue counts the threads waiting
// in it, so a test with real threads can wait until a thread is blocked
// instead of sleeping and hoping.

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace shipping {

// [snippet:queue]
// A snapshot of the queue, taken under its lock: how many items it holds,
// and how many threads are blocked in it right now. A test reads it to know,
// not guess, that a thread is waiting. By the time the caller looks, the
// real queue may already have moved on; the snapshot was true when taken.
struct QueueStats {
    std::size_t size = 0;
    std::size_t waiting_producers = 0;  // blocked in push(): the queue is full
    std::size_t waiting_consumers = 0;  // blocked in pop(): the queue is empty
};

// Thread safety: safe, for any number of producers and consumers.
// push() waits while the queue is full, and returns false, dropping the
// item, if the queue is closed. pop() waits while the queue is empty, and
// returns std::nullopt only once it is closed and empty.
//
// CondVar is std::condition_variable, except in tests. It must offer
// wait(lock, ready), notify_one(), and notify_all(), and be constructible
// from the constructor's `cond_var_args`.
//
// T is the item type. `= std::condition_variable` is a default template
// argument: BoundedQueue<std::string> uses the real one, and only a test
// writes the second argument.
template <typename T, typename CondVar = std::condition_variable>
class BoundedQueue {
    // Refuses, at compile time, an item type whose move can throw. Items
    // are moved in and out of the queue; once pop() has removed an item, a
    // move that threw on the way out would lose it.
    static_assert(std::is_nothrow_move_constructible_v<T>);

public:
    // capacity: the most items the queue holds; throws std::invalid_argument
    // for 0, since a queue with no room could never accept a push.
    // `typename... CondVarArgs` is a parameter pack: any number of extra
    // arguments, of any types, taken by reference. The same arguments are
    // given to both condition variables. std::condition_variable takes
    // none, so ordinary code passes none; a test passes its Script, so both
    // scripted condition variables share one script.
    template <typename... CondVarArgs>
    explicit BoundedQueue(std::size_t capacity, CondVarArgs&... cond_var_args)
        : not_full_(cond_var_args...), not_empty_(cond_var_args...), capacity_(capacity) {
        if (capacity == 0) {
            throw std::invalid_argument("a bounded queue needs room for one item");
        }
    }

    // Not copyable: a mutex and condition variables cannot be copied, and
    // a copy of a queue that threads are blocked in would mean nothing.
    BoundedQueue(const BoundedQueue&) = delete;
    BoundedQueue& operator=(const BoundedQueue&) = delete;

    [[nodiscard]] bool push(T item);
    std::optional<T> pop();
    void close();  // wakes every waiting thread; queued items can still be popped
    [[nodiscard]] QueueStats stats() const;

private:
    // Counts the calling thread as waiting for as long as it exists.
    // An RAII guard: the constructor adds one to the count it is given and
    // the destructor takes one away, so the count goes back down however
    // the wait ends, even by an exception. It holds a reference to the
    // count, not a copy, and is created and destroyed while mutex_ is held,
    // which is what makes the plain size_t safe to change.
    class Waiting {
    public:
        explicit Waiting(std::size_t& count) noexcept : count_(count) { ++count_; }
        ~Waiting() { --count_; }
        Waiting(const Waiting&) = delete;
        Waiting& operator=(const Waiting&) = delete;

    private:
        std::size_t& count_;
    };

    // One mutex guards all the state below. `mutable` lets stats(), a const
    // function, still lock it: locking does not change what the queue holds.
    mutable std::mutex mutex_;
    CondVar not_full_;                   // producers wait here
    CondVar not_empty_;                  // consumers wait here
    std::deque<T> items_;                // guarded by mutex_
    bool closed_ = false;                // guarded by mutex_
    std::size_t waiting_producers_ = 0;  // guarded by mutex_
    std::size_t waiting_consumers_ = 0;  // guarded by mutex_
    const std::size_t capacity_;         // never changes, so needs no lock
};
// [/snippet:queue]

// [snippet:push-pop]
// Adds an item, waiting while the queue is full. Returns true once the item
// is queued, or false, without queuing it, if the queue is or becomes closed.
// The item is taken by value, so the caller can move it in.
template <typename T, typename CondVar>
bool BoundedQueue<T, CondVar>::push(T item) {
    // The extra braces are a scope for the lock: it is released at the
    // closing brace, before the notify below.
    {
        // unique_lock (not scoped_lock) because wait() must be able to let
        // go of the lock while it waits and take it back before returning.
        std::unique_lock lock(mutex_);
        if (!closed_ && items_.size() == capacity_) {
            // Counted as a waiting producer from here to the end of this if.
            const Waiting waiting(waiting_producers_);
            // wait(lock, ready) first checks ready(); while it is false, it
            // releases the lock, sleeps until notified, takes the lock back,
            // and checks again. So a spurious wakeup or a slot taken by another
            // producer just means waiting again. The lambda captures `this`
            // to read the members. It returns with the lock held.
            not_full_.wait(lock, [this] { return closed_ || items_.size() < capacity_; });
        }
        // Either way, the lock is held here, and the queue is closed or has
        // room. A closed queue refuses the item, even if there is room.
        if (closed_) {
            return false;
        }
        items_.push_back(std::move(item));
    }
    // Wake one consumer that may be waiting for an item. This is done after
    // the lock is released, so the woken thread does not wake only to find
    // the mutex still held.
    not_empty_.notify_one();
    return true;
}

// Takes the oldest item, waiting while the queue is empty. Returns
// std::nullopt only when the queue is closed and has no items left; items
// queued before close() are still handed out first.
template <typename T, typename CondVar>
std::optional<T> BoundedQueue<T, CondVar>::pop() {
    // Declared outside the lock's scope so it survives it; empty for now.
    std::optional<T> item;
    {
        std::unique_lock lock(mutex_);
        if (!closed_ && items_.empty()) {
            const Waiting waiting(waiting_consumers_);
            // Same loop as in push: wakes only to a closed queue or an item.
            not_empty_.wait(lock, [this] { return closed_ || !items_.empty(); });
        }
        // Lock held; there is an item, or the queue is closed. Checking for
        // items first is what lets a closed queue still be drained.
        if (items_.empty()) {
            return std::nullopt;  // closed, and every item has been taken
        }
        // Move the front item into `item`, then remove the moved-from
        // element from the deque. front() must be read before pop_front(),
        // which destroys it.
        item.emplace(std::move(items_.front()));
        items_.pop_front();
    }
    // A slot is free now: wake one producer that may be waiting for room.
    not_full_.notify_one();
    return item;
}
// [/snippet:push-pop]

template <typename T, typename CondVar>
void BoundedQueue<T, CondVar>::close() {
    {
        const std::scoped_lock lock(mutex_);
        closed_ = true;
    }
    not_full_.notify_all();
    not_empty_.notify_all();
}

// [snippet:stats]
// Takes the lock like every other reader, so the three numbers are read
// together and none is read while another thread is changing it.
// scoped_lock is enough here: nothing waits, so the lock is simply held
// until the function returns. The braces build a QueueStats from the three
// values, in the order its members are declared.
template <typename T, typename CondVar>
QueueStats BoundedQueue<T, CondVar>::stats() const {
    const std::scoped_lock lock(mutex_);
    return {items_.size(), waiting_producers_, waiting_consumers_};
}
// [/snippet:stats]

}  // namespace shipping
