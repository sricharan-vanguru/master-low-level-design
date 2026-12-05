#include "scheduler.hpp"

#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>

namespace sched {

namespace {

// The text of a stored exception, for TaskInfo::error. Rethrowing it is the only way to look
// inside a std::exception_ptr.
std::string message_of(const std::exception_ptr& error) {
    if (!error) return {};
    try {
        std::rethrow_exception(error);
    } catch (const std::exception& thrown) {
        return thrown.what();
    } catch (...) {
        return "unknown exception";
    }
}

// [snippet:next-slot]
// When a periodic task runs next. Its runs are planned at first, first + period,
// first + 2 * period, ... and the next run is the first planned time after `now` (when the
// run just finished). Counting from the planned time rather than from the finish keeps a
// steady beat: a task every 10 seconds whose runs take 2 seconds starts at 10, 20, 30, not
// at 10, 22, 34. If planned times have already gone by (the run was late or took more than a
// period), those runs are skipped, not run back to back to catch up.
TimePoint next_slot(TimePoint planned, Duration period, TimePoint now) {
    TimePoint next = planned + period;
    if (next <= now) {
        // (now - next) / period divides two durations: a whole number of periods, rounded
        // down. Adding one more period than that lands on the first planned time after now.
        next += ((now - next) / period + 1) * period;
    }
    return next;
}
// [/snippet:next-slot]

}  // namespace

// [snippet:constructor]
Scheduler::Scheduler(Clock& clock, std::size_t workers) : clock_(clock) {
    if (workers == 0) throw std::invalid_argument("a scheduler needs at least one worker");
    // Allocate before starting anything, so the push_back below cannot throw.
    worker_ids_.reserve(workers);
    threads_.reserve(workers);
    // The lambda captures `this`; the destructor removes it before the scheduler is gone.
    waker_id_ = clock_.add_waker([this] { time_moved(); });
    try {
        for (std::size_t i = 0; i < workers; ++i) {
            threads_.emplace_back([this] { work(); });
            worker_ids_.push_back(threads_.back().get_id());
        }
    } catch (...) {
        // A thread failed to start. A constructor that throws gets no destructor call, so
        // stop and join the threads already started here, then let the error through. (A
        // std::jthread's own destructor would join, but these workers do not watch its stop
        // token, so they would never end.)
        {
            std::lock_guard lock(mutex_);
            phase_ = Phase::stopped;
        }
        wake_.notify_all();
        for (std::jthread& worker : threads_) worker.join();
        clock_.remove_waker(waker_id_);
        throw;
    }
}

Scheduler::~Scheduler() {
    shutdown(ShutdownPolicy::discard);
    // After this, the clock never calls the waker, whose lambda points at this object.
    clock_.remove_waker(waker_id_);
}
// [/snippet:constructor]

Scheduled Scheduler::schedule_once(Duration delay, Task task) {
    return add(delay, Duration::zero(), std::move(task));
}

Scheduled Scheduler::schedule_every(Duration first_delay, Duration period, Task task) {
    if (period <= Duration::zero()) return {0, Refusal::bad_period};
    return add(first_delay, period, std::move(task));
}

// [snippet:add]
// Accepts a task (period zero: run once). The refusals are checked first, so a refused task
// changes nothing.
Scheduled Scheduler::add(Duration delay, Duration period, Task task) {
    if (!task) return {0, Refusal::empty_task};
    if (delay < Duration::zero()) return {0, Refusal::negative_delay};

    std::lock_guard lock(mutex_);
    if (phase_ != Phase::running) return {0, Refusal::shut_down};
    // Allocate everything the task will ever need before changing any state: its queue node,
    // then its record. If either throws std::bad_alloc the scheduler is exactly as it was
    // (try_emplace adds nothing when it throws), and the error reaches the caller.
    Queue::node_type slot = new_slot();
    const TaskId id = next_id_;
    Record& rec = records_.try_emplace(id).first->second;
    // Nothing below allocates or throws.
    ++next_id_;
    rec.task.swap(task);  // the record now owns the callable; swap never throws
    rec.period = period;
    rec.slot = std::move(slot);
    make_due(rec, id, clock_.now() + delay);
    return {id, Refusal::none};
}
// [/snippet:add]

// A queue node with nothing in it yet. Making it allocates, so it is made before any change.
Scheduler::Queue::node_type Scheduler::new_slot() {
    Queue scratch;
    scratch.insert(QueueKey{});
    return scratch.extract(scratch.begin());
}

// Puts the task in the queue to run at `due`, reusing the node the task already owns. This
// cannot fail: inserting a node allocates nothing, and comparing keys cannot throw. The caller
// holds the lock.
void Scheduler::make_due(Record& rec, TaskId id, TimePoint due) noexcept {
    rec.slot.value() = QueueKey{due, next_seq_++, id};
    rec.where = queue_.insert(std::move(rec.slot)).position;
    rec.state = TaskState::pending;
    wake_.notify_all();  // the front may now be earlier, so sleeping workers look again
}

// [snippet:work]
// The loop each worker thread runs until shutdown. It holds the lock all the time except while
// it sleeps (a condition-variable wait releases the lock and takes it again on waking) and
// while it runs a task (run_front releases it). A wait can return without a notify (a
// "spurious wake-up"), so after every wait it starts again from the top and looks afresh.
// noexcept: if anything in here threw, std::terminate would stop the program, rather than
// leave a worker silently gone.
void Scheduler::work() noexcept {
    std::unique_lock lock(mutex_);
    for (;;) {
        if (queue_.empty()) {
            // Nothing queued. Once shutdown has begun nothing more can be queued, so the
            // thread ends; until then, sleep until something is scheduled.
            if (phase_ != Phase::running) return;
            wake_.wait(lock);
            continue;
        }
        const TimePoint due = queue_.begin()->due;
        if (due > clock_.now()) {
            // The front task is not due yet: sleep until it is, or until something changes
            // (an earlier task, a cancel, the manual clock moving). After shutdown begins the
            // queue holds only due tasks, so a worker never waits here then.
            clock_.wait_until(lock, wake_, due);
            continue;
        }
        run_front(lock);
    }
}
// [/snippet:work]

// [snippet:run]
// Runs the task at the front of the queue. Called by a worker with the lock held; returns with
// it held. The task runs with the lock released, for two reasons. Other workers, and callers
// of schedule or cancel, must not wait while a slow task runs. And a task may call the
// scheduler (schedule a follow-up, cancel itself): with the lock held, that call would try to
// lock a mutex its own thread already holds, which deadlocks.
void Scheduler::run_front(std::unique_lock<std::mutex>& lock) noexcept {
    // Leave the queue and become running in one locked step, so cancel sees the task as
    // pending or as running, never in between.
    Queue::node_type node = queue_.extract(queue_.begin());
    const QueueKey key = node.value();
    Record& rec = record(key.id);
    rec.slot = std::move(node);  // kept for the next run of a periodic task
    rec.state = TaskState::running;
    ++rec.runs;
    ++running_;
    Task task;
    task.swap(rec.task);  // the worker holds the callable during the run

    lock.unlock();
    std::exception_ptr error;
    try {
        task();
    } catch (...) {
        // Whatever the task throws stops here and is recorded. If it left the thread's
        // function, std::terminate would end the whole program. current_exception() does
        // not throw.
        error = std::current_exception();
    }
    lock.lock();

    bool again = false;
    if (error) {
        // A failure ends the task, periodic or not: the scheduler cannot tell whether the next
        // run would fail the same way, and repeating a failure quietly would hide it.
        rec.state = TaskState::failed;
        rec.error = error;
    } else if (rec.period == Duration::zero()) {
        rec.state = TaskState::succeeded;
    } else if (rec.cancel_requested) {
        rec.state = TaskState::cancelled;
        rec.reason = CancelReason::by_request;
    } else if (phase_ != Phase::running) {
        rec.state = TaskState::cancelled;
        rec.reason = CancelReason::shutdown;
    } else {
        make_due(rec, key.id, next_slot(key.due, rec.period, clock_.now()));
        rec.task.swap(task);  // hand the callable back for the next run
        again = true;
    }
    if (!again) {
        // The task will never run again, so free its callable now, but with the lock released:
        // the callable's destructor (and those of whatever a lambda captured) may call the
        // scheduler. The run counts as running until this is done, so when wait_until_idle
        // returns, the callable of every task whose last run has ended has been destroyed.
        lock.unlock();
        task = nullptr;
        lock.lock();
    }
    --running_;
    changed_.notify_all();  // wait_until_idle may be waiting for this run to end
}
// [/snippet:run]

// [snippet:cancel]
CancelResult Scheduler::cancel(TaskId id) {
    // Declared before the lock, so it is destroyed after the lock is released (locals are
    // destroyed in reverse order). It receives the callable of a task cancelled here.
    Task doomed;
    std::lock_guard lock(mutex_);
    const auto found = records_.find(id);
    if (found == records_.end()) return CancelResult::unknown_task;
    Record& rec = found->second;
    switch (rec.state) {
        case TaskState::pending:
            rec.slot = queue_.extract(rec.where);  // out of the queue; the task keeps its node
            rec.state = TaskState::cancelled;
            rec.reason = CancelReason::by_request;
            doomed.swap(rec.task);
            changed_.notify_all();  // a due task left the queue: we may be idle now
            return CancelResult::cancelled;
        case TaskState::running:
            // The worker reads this flag when the run ends; see CancelResult::running.
            rec.cancel_requested = true;
            return CancelResult::running;
        case TaskState::succeeded:
        case TaskState::failed:
        case TaskState::cancelled:
            return CancelResult::already_finished;
    }
    return CancelResult::already_finished;  // not reached: the switch covers every state
}
// [/snippet:cancel]

// [snippet:shutdown]
void Scheduler::shutdown(ShutdownPolicy policy) {
    if (on_worker_thread()) throw std::logic_error("shutdown called from a task");
    std::unique_lock lock(mutex_);
    if (phase_ != Phase::running) {
        // Another thread has begun the shutdown, or it is done: wait until it is done.
        changed_.wait(lock, [this] { return phase_ == Phase::stopped; });
        return;
    }
    phase_ = Phase::stopping;  // from here on, add() refuses and nothing is rescheduled

    // Take out of the queue every task that must not run: all of them for discard, and for
    // drain those not yet due at this moment. With a manual clock, waiting for a later task
    // could wait forever. What stays in the queue is due, so the workers run it and then end.
    const TimePoint cutoff = clock_.now();
    for (auto it = queue_.begin(); it != queue_.end();) {
        if (policy == ShutdownPolicy::drain && it->due <= cutoff) {
            ++it;
            continue;
        }
        Record& rec = record(it->id);
        const auto after = std::next(it);  // extract invalidates `it` only
        rec.slot = queue_.extract(it);
        rec.state = TaskState::cancelled;
        rec.reason = CancelReason::shutdown;
        it = after;
    }
    wake_.notify_all();     // sleeping workers wake, run what is left, and end
    changed_.notify_all();  // tasks left the queue

    // Join with the lock released: the workers need it to finish. Only the thread that moved
    // phase_ to stopping gets here, so no thread is joined twice.
    lock.unlock();
    for (std::jthread& worker : threads_) worker.join();
    lock.lock();
    phase_ = Phase::stopped;
    changed_.notify_all();  // release any second caller of shutdown
}
// [/snippet:shutdown]

// [snippet:time-moved]
// Called by a ManualClock after each advance, on the thread that advanced it. Taking the lock
// before notifying is what prevents a lost wake-up. A worker goes to sleep in two steps: it
// reads the time while holding the lock, then waits, which releases the lock. If the clock
// moved and notified between those two steps, no one would be waiting yet: the notify would be
// lost, and the worker would sleep through a task that is now due. Because this function needs
// the lock, it runs either before the worker reads the time (and the worker sees the new time,
// which advance stored before calling this) or after the wait has released the lock (and the
// worker, already waiting, gets the notify).
void Scheduler::time_moved() noexcept {
    std::lock_guard lock(mutex_);
    wake_.notify_all();
}
// [/snippet:time-moved]

bool Scheduler::accepting() const {
    std::lock_guard lock(mutex_);
    return phase_ == Phase::running;
}

std::optional<TaskInfo> Scheduler::info(TaskId id) const {
    TaskInfo result;
    std::exception_ptr error;
    {
        std::lock_guard lock(mutex_);
        const auto found = records_.find(id);
        if (found == records_.end()) return std::nullopt;
        const Record& rec = found->second;
        result.state = rec.state;
        result.runs = rec.runs;
        result.reason = rec.reason;
        error = rec.error;  // copying an exception_ptr only adds a reference
    }
    // Build the text outside the lock: it allocates, and other threads need not wait for it.
    result.error = message_of(error);
    return result;
}

// [snippet:idle]
void Scheduler::wait_until_idle() {
    if (on_worker_thread()) throw std::logic_error("wait_until_idle called from a task");
    std::unique_lock lock(mutex_);
    // idle() is checked with the lock held, and everything that can make it true (a run
    // ending, a task leaving the queue) changes state and notifies changed_ under the same
    // lock, so this cannot miss its wake-up.
    changed_.wait(lock, [this] { return idle(); });
}

// True when no task is running and the front of the queue (if any) is not yet due. The caller
// holds the lock.
bool Scheduler::idle() const {
    return running_ == 0 && (queue_.empty() || queue_.begin()->due > clock_.now());
}
// [/snippet:idle]

bool Scheduler::on_worker_thread() const {
    return std::find(worker_ids_.begin(), worker_ids_.end(), std::this_thread::get_id()) !=
           worker_ids_.end();
}

// Every id in the queue, and every id the scheduler looks up internally, has a record.
Scheduler::Record& Scheduler::record(TaskId id) { return records_.find(id)->second; }

}  // namespace sched
