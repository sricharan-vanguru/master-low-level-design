#pragma once

#include <algorithm>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace flow {

// [snippet:policy]
// What push() does when the queue is full. Chosen once, when the queue is
// made, by the code that knows what the items are worth.
enum class WhenFull {
    block,        // wait until a consumer makes room
    reject,       // refuse the new item at once; the producer decides
    drop_oldest,  // make room by discarding the oldest queued item
};

// What happened to one push(). push() is [[nodiscard]], so a caller that
// ignores this gets a compiler warning: under reject, ignoring it would
// mean losing an item without noticing.
enum class PushResult {
    accepted,
    accepted_after_drop,  // accepted, and the oldest item was discarded
    rejected,             // full, and the policy is WhenFull::reject
    closed,               // close() was called; the item was not queued
};

// Numbers that make overflow visible. stats() returns a copy, all taken
// under one lock, so the four numbers describe the same moment.
struct QueueStats {
    std::size_t size = 0;        // items queued right now
    std::size_t high_water = 0;  // the largest size ever reached
    std::size_t dropped = 0;     // items discarded by drop_oldest
    std::size_t rejected = 0;    // items refused by reject
};
// [/snippet:policy]

// [snippet:queue]
// Thread safety: safe. Any number of producers may call push() and any
// number of consumers pop() at the same time.
//
// Producer contract: push() blocks only under WhenFull::block. Under the
// other policies it never waits, and its result says what happened.
// Consumer contract: pop() waits for an item, and returns std::nullopt
// only once the queue is closed and empty. Consumers that loop until
// std::nullopt together receive, each exactly once, every accepted item
// that was not later dropped.
//
// push() takes the item by value: a rejected or closed item is destroyed,
// so a caller that may want to retry must keep its own copy.
template <typename T>
class BoundedQueue {
    // Moving an item in or out must not throw, or a failure halfway through
    // push() or pop() could leave an item in neither place.
    // static_assert is checked by the compiler: BoundedQueue<T> does not
    // compile for a T whose move constructor may throw.
    static_assert(std::is_nothrow_move_constructible_v<T>);

public:
    // Makes an empty, open queue that holds at most `capacity` items and
    // follows `policy` when full. Throws std::invalid_argument for a
    // capacity of 0, which no push could ever fit into.
    BoundedQueue(std::size_t capacity, WhenFull policy) : capacity_(capacity), policy_(policy) {
        if (capacity == 0) {
            throw std::invalid_argument("a bounded queue needs room for one item");
        }
    }

    // Not copyable: a copy would have its own mutex and items, and threads
    // sharing "the queue" must all share this one. Declaring the copy
    // operations also means no move is generated, so it cannot be moved.
    BoundedQueue(const BoundedQueue&) = delete;
    BoundedQueue& operator=(const BoundedQueue&) = delete;

    // Producers: offers one item; the result says what happened to it.
    [[nodiscard]] PushResult push(T item);
    // Consumers: takes the oldest item, waiting for one if the queue is
    // empty. An empty optional means "closed, and nothing left".
    std::optional<T> pop();

    // No item is accepted after this. Wakes every waiting producer and
    // consumer; consumers still receive the items already queued.
    void close();

    [[nodiscard]] QueueStats stats() const;
    [[nodiscard]] std::size_t capacity() const noexcept { return capacity_; }

private:
    // One mutex guards everything that changes: the items, the closed flag,
    // and the numbers. mutable, because stats() is const and locks it.
    mutable std::mutex mutex_;
    std::condition_variable not_full_;   // producers wait here (block policy)
    std::condition_variable not_empty_;  // consumers wait here
    std::deque<T> items_;                // guarded by mutex_; at most capacity_ when unlocked
    bool closed_ = false;                // guarded by mutex_
    QueueStats stats_;                   // guarded by mutex_; size filled in by stats()
    // Set once by the constructor and never changed, so they need no lock.
    const std::size_t capacity_;
    const WhenFull policy_;
};
// [/snippet:queue]

// [snippet:push]
// Offers `item` to the queue. Under block, waits for room (or for close).
// Under reject and drop_oldest, never waits. Returns what happened. The
// item is taken by value: the caller's argument is copied or moved into
// `item`, and if it is refused, it is destroyed when push returns.
template <typename T>
PushResult BoundedQueue<T>::push(T item) {
    // Locals are destroyed in reverse order, so `discarded` (declared
    // first) outlives the lock below and is destroyed after it.
    std::optional<T> discarded;  // destroyed after the lock is released
    PushResult result = PushResult::accepted;
    {  // the lock's scope
        // unique_lock, because wait() must be able to unlock and relock it.
        std::unique_lock lock(mutex_);
        if (policy_ == WhenFull::block) {
            // Sleeps until there is room or the queue is closed. wait()
            // checks the condition first, releases mutex_ while it sleeps,
            // relocks before it returns, and rechecks after every wakeup,
            // including a spurious one. [this] lets the lambda read members.
            not_full_.wait(lock, [this] { return closed_ || items_.size() < capacity_; });
        }
        // From here on mutex_ is held, under every policy.
        if (closed_) {
            return PushResult::closed;  // the item is destroyed on the way out
        }
        if (items_.size() == capacity_) {  // full (never true under block)
            if (policy_ == WhenFull::reject) {
                ++stats_.rejected;
                return PushResult::rejected;
            }
            // drop_oldest: add the new item first, so that if push_back
            // throws, nothing has been discarded (strong guarantee).
            items_.push_back(std::move(item));
            // Moves the oldest item's contents out into `discarded` (cannot
            // throw: T's move is noexcept), then removes the moved-from
            // shell. The deque is back to exactly capacity_ items.
            discarded.emplace(std::move(items_.front()));
            items_.pop_front();
            ++stats_.dropped;
            result = PushResult::accepted_after_drop;
        } else {
            items_.push_back(std::move(item));  // room: just add it
        }
        stats_.high_water = std::max(stats_.high_water, items_.size());
    }  // mutex_ unlocked here
    // One item was added, so one waiting consumer can take it. Notified
    // after unlocking, so the consumer does not wake only to wait for the
    // mutex.
    not_empty_.notify_one();
    return result;
}  // `discarded` is destroyed here, unlocked; `item` (moved from) as push returns
// [/snippet:push]

// [snippet:pop]
// Takes the oldest item, waiting while the queue is empty and open. After
// close(), it still returns the queued items one by one, and only when
// none are left returns std::nullopt.
template <typename T>
std::optional<T> BoundedQueue<T>::pop() {
    std::optional<T> item;  // empty until an item is moved into it
    {
        std::unique_lock lock(mutex_);
        // Sleeps until there is an item or the queue is closed; it releases
        // mutex_ while asleep and rechecks the condition after each wakeup.
        not_empty_.wait(lock, [this] { return closed_ || !items_.empty(); });
        // Woken with an empty queue means the queue was closed.
        if (items_.empty()) {
            return std::nullopt;  // closed, and every item has been taken
        }
        // There is an item (whether or not the queue is closed): move it
        // out, then remove the moved-from shell from the front.
        item.emplace(std::move(items_.front()));
        items_.pop_front();
    }  // mutex_ unlocked here
    not_full_.notify_one();  // one item out, room for one producer
    return item;
}

// Marks the queue closed. Calling it again does no harm. Queued items
// stay queued for the consumers.
template <typename T>
void BoundedQueue<T>::close() {
    {
        // closed_ is changed under mutex_, the mutex the waiters use, so a
        // waiter cannot check it, miss the change, and then sleep forever.
        const std::scoped_lock lock(mutex_);
        closed_ = true;
    }
    // Wakes every waiter on both sides. Each rechecks its condition and
    // finds closed_ true: a producer returns closed, and a consumer takes
    // an item if one is left, or returns std::nullopt.
    not_full_.notify_all();
    not_empty_.notify_all();
}

// A copy of the numbers, taken under the lock, with the current size.
template <typename T>
QueueStats BoundedQueue<T>::stats() const {
    const std::scoped_lock lock(mutex_);
    QueueStats copy = stats_;
    copy.size = items_.size();  // the size is not stored; it is read now
    return copy;
}
// [/snippet:pop]

// [snippet:close-on-exit]
// Closes a queue when it goes out of scope, on every path, including an
// exception. Declare it after the consumers' threads: it is then destroyed
// first, so the queue is closed before the threads are joined.
template <typename T>
class CloseOnExit {
public:
    // Remembers the queue; does nothing else until it is destroyed.
    explicit CloseOnExit(BoundedQueue<T>& queue) noexcept : queue_(&queue) {}
    // Not copyable: one guard for one scope. A copy would close the queue
    // when whichever copy was destroyed first.
    CloseOnExit(const CloseOnExit&) = delete;
    CloseOnExit& operator=(const CloseOnExit&) = delete;
    // The whole point: leaving the scope, normally or by an exception,
    // closes the queue, which lets blocked consumers finish.
    ~CloseOnExit() { queue_->close(); }

private:
    BoundedQueue<T>* queue_;  // not owned: the queue must outlive the guard
};
// [/snippet:close-on-exit]

}  // namespace flow
