#pragma once

// A stand-in for std::condition_variable that lets a test in one thread
// play out what other threads do while a thread waits, step by step, the
// same way on every run.

#include <deque>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <utility>

namespace shipping::testing {

// [snippet:scripted]
// Thrown when a thread waits and nothing left in the script will wake it.
// With real threads, that thread would hang.
struct BlockedForever : std::runtime_error {
    BlockedForever() : std::runtime_error("a thread waits, and nothing will ever wake it") {}
};

// What the other threads do, in order, while a thread waits. A test fills
// it with steps before calling the queue; each wait then uses up steps from
// the front. Both condition variables of a queue share one Script.
class Script {
public:
    // Another thread runs `step`. A step must not wait itself.
    // std::function<void()> holds any callable taking nothing, here usually
    // a lambda; it is moved into the list rather than copied.
    void then(std::function<void()> step) { steps_.push_back(std::move(step)); }
    // The waiting thread wakes without being notified, as the standard allows.
    // An empty std::function (nullptr) is the marker for "wake up now".
    void then_spurious_wakeup() { steps_.push_back(nullptr); }
    // True once every step has run: a test checks it to prove that the
    // interleaving it describes really happened.
    [[nodiscard]] bool finished() const noexcept { return steps_.empty(); }

private:
    // The condition variable may read and change the private members below.
    friend class ScriptedCondVar;
    std::deque<std::function<void()>> steps_;
    // True while some thread is inside a wait. Kept here, not in each
    // condition variable, so a step that waits on either one is caught.
    bool waiting_ = false;
};

// wait() never blocks. It lets go of the lock and runs the script's steps,
// as if other threads ran them, until a step notifies this condition
// variable or the script says to wake up spuriously; then it takes the
// lock back. There is only ever one waiting thread, so notify_one and
// notify_all both wake it.
class ScriptedCondVar {
public:
    // Keeps a pointer to the script, not a copy, so the script must outlive
    // the queue. A test declares the Script first for that reason.
    explicit ScriptedCondVar(Script& script) noexcept : script_(&script) {}

    // One wait, as a real wait(lock) would do it, but in this thread: called
    // with the lock held, returns with the lock held, and in between runs
    // steps with the lock released. Throws BlockedForever if the steps run
    // out first, and std::logic_error if a step itself tries to wait, since
    // the script models only one waiting thread at a time.
    void wait(std::unique_lock<std::mutex>& lock) {
        if (script_->waiting_) throw std::logic_error("a script step must not wait");
        notified_ = false;  // a notify from before the wait is lost, as with the real one
        script_->waiting_ = true;
        // Let go of the lock, as a real wait does, so that the steps can
        // call the queue's members, which take the lock themselves.
        lock.unlock();
        // However the wait ends, even by a step throwing, it ends as a real
        // wait does: with the lock held again.
        const Relock relock{*script_, lock};
        // Run steps until one of them notifies this condition variable. A
        // notify is noticed only when the step that made it has finished, so
        // one step can push an item and also take it before the waiter wakes.
        while (!notified_) {
            if (script_->steps_.empty()) throw BlockedForever();
            // Take the next step out of the script, so that it runs once and
            // the next wait starts from the step after it.
            const std::function<void()> step = std::move(script_->steps_.front());
            script_->steps_.pop_front();
            if (!step) break;  // a spurious wakeup
            step();
        }
    }

    // The loop the standard specifies for std::condition_variable's
    // wait(lock, ready).
    // Ready is the type of whatever callable the queue passes, here its
    // lambda. Waiting again after every wakeup until ready() is true is what
    // makes a spurious wakeup or a stolen item harmless.
    template <typename Ready>
    void wait(std::unique_lock<std::mutex>& lock, Ready ready) {
        while (!ready()) wait(lock);
    }

    // A notify only sets a flag that the waiting loop above reads. Each
    // condition variable has its own flag, so notifying not_full_ does not
    // wake a consumer waiting on not_empty_.
    void notify_one() noexcept { notified_ = true; }
    void notify_all() noexcept { notified_ = true; }

private:
    // An RAII guard for the end of a wait. Its destructor runs when wait()
    // returns or when an exception leaves it, and either way marks the
    // thread as no longer waiting and takes the lock back.
    struct Relock {
        Script& script;
        std::unique_lock<std::mutex>& lock;
        ~Relock() {
            script.waiting_ = false;
            lock.lock();
        }
    };

    Script* script_;
    bool notified_ = false;
};
// [/snippet:scripted]

}  // namespace shipping::testing
