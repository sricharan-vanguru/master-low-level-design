#include "scheduler.hpp"

#include <algorithm>
#include <iterator>
#include <optional>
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

// [snippet:backoff]
// How long to wait before retry number `retry` (1 for the first): first_backoff, doubled for
// each earlier retry, but never more than max_backoff. It stops doubling at the cap, and
// doubles only values at most half the cap, so the multiplication cannot overflow.
Duration backoff(const RetryPolicy& policy, int retry) {
    Duration wait = policy.first_backoff;
    for (int i = 1; i < retry && wait < policy.max_backoff; ++i)
        wait = wait > policy.max_backoff / 2 ? policy.max_backoff : wait * 2;
    return std::min(wait, policy.max_backoff);
}
// [/snippet:backoff]

Batch refused(Refusal refusal, std::size_t spec) {
    Batch batch;
    batch.refusal = refusal;
    batch.spec = spec;
    return batch;
}

// Sorts a list and drops repeats, so a dependency named twice counts once. No allocation.
template <typename T>
void dedupe(std::vector<T>& list) {
    std::sort(list.begin(), list.end());
    list.erase(std::unique(list.begin(), list.end()), list.end());
}

// The checks that need only the spec itself (and the size of its batch).
Refusal check_alone(const TaskSpec& spec, std::size_t count) {
    if (!spec.task) return Refusal::empty_task;
    if (spec.delay < Duration::zero()) return Refusal::negative_delay;
    if (spec.period < Duration::zero()) return Refusal::bad_period;
    const RetryPolicy& retry = spec.retry;
    if (retry.max_retries < 0) return Refusal::bad_retry;
    if (retry.max_retries > 0 &&
        (retry.first_backoff <= Duration::zero() || retry.max_backoff < retry.first_backoff))
        return Refusal::bad_retry;
    for (const std::size_t index : spec.after_spec)
        if (index >= count) return Refusal::unknown_dependency;
    return Refusal::none;
}

// [snippet:find-cycle]
// Returns the position of a spec that is on a cycle of after_spec links, or waits for one,
// or nullopt if there is no cycle. This is Kahn's method: repeatedly take out a spec whose
// in-batch dependencies have all been taken out already. In a graph without cycles every spec
// is taken out in the end; the specs left over are on a cycle or behind one.
// Ids of tasks already scheduled cannot form a cycle: they can only point at older tasks.
std::optional<std::size_t> find_cycle(const std::vector<TaskSpec>& specs) {
    const std::size_t count = specs.size();
    std::vector<std::size_t> left(count);                 // in-batch dependencies not taken out
    std::vector<std::vector<std::size_t>> users(count);   // users[j]: the specs waiting for j
    std::vector<std::size_t> ready;                       // specs with left == 0, to take out
    for (std::size_t i = 0; i < count; ++i) {
        left[i] = specs[i].after_spec.size();
        for (const std::size_t j : specs[i].after_spec) users[j].push_back(i);
        if (left[i] == 0) ready.push_back(i);
    }
    std::size_t taken = 0;
    while (!ready.empty()) {
        const std::size_t j = ready.back();
        ready.pop_back();
        ++taken;
        for (const std::size_t user : users[j])
            if (--left[user] == 0) ready.push_back(user);
    }
    if (taken == count) return std::nullopt;
    for (std::size_t i = 0; i < count; ++i)
        if (left[i] != 0) return i;
    return std::nullopt;  // not reached: taken < count means some spec is left over
}
// [/snippet:find-cycle]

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
    TaskSpec spec;
    spec.task = std::move(task);
    spec.delay = delay;
    return schedule(std::move(spec));
}

Scheduled Scheduler::schedule_every(Duration first_delay, Duration period, Task task) {
    if (period <= Duration::zero()) return {0, Refusal::bad_period};
    TaskSpec spec;
    spec.task = std::move(task);
    spec.delay = first_delay;
    spec.period = period;
    return schedule(std::move(spec));
}

Scheduled Scheduler::schedule(TaskSpec spec) {
    std::vector<TaskSpec> one;
    one.push_back(std::move(spec));
    const Batch batch = schedule_all(std::move(one));
    if (!batch.ok()) return {0, batch.refusal};
    return {batch.ids.front(), Refusal::none};
}

// The checks against tasks already scheduled. The caller holds the lock.
Refusal Scheduler::check_existing(const TaskSpec& spec) {
    for (const TaskId dependency : spec.after) {
        const auto found = records_.find(dependency);
        if (found == records_.end()) return Refusal::unknown_dependency;
        const Record& rec = found->second;
        if (rec.period != Duration::zero()) return Refusal::periodic_dependency;
        if (rec.state == TaskState::failed || rec.state == TaskState::cancelled)
            return Refusal::dependency_finished;
    }
    return Refusal::none;
}

// [snippet:schedule-all]
// Accepts a batch of tasks, all or nothing, in four stages: checks that need no lock, checks
// against the scheduler's state, allocating everything, and then changing the scheduler's
// state with steps that cannot fail. So a refusal, or a std::bad_alloc while allocating,
// leaves the scheduler exactly as it was.
Batch Scheduler::schedule_all(std::vector<TaskSpec> specs) {
    const std::size_t count = specs.size();

    // 1. Checks that need no lock: each spec alone, then the links within the batch.
    for (std::size_t i = 0; i < count; ++i) {
        if (const Refusal refusal = check_alone(specs[i], count); refusal != Refusal::none)
            return refused(refusal, i);
        dedupe(specs[i].after);
        dedupe(specs[i].after_spec);
    }
    for (std::size_t i = 0; i < count; ++i)
        for (const std::size_t j : specs[i].after_spec)
            if (specs[j].period != Duration::zero())
                return refused(Refusal::periodic_dependency, i);
    if (const std::optional<std::size_t> bad = find_cycle(specs))
        return refused(Refusal::dependency_cycle, *bad);

    // Allocations that need no lock: how many new dependents each existing task gets, and
    // room for the ids to return.
    std::map<TaskId, std::size_t> extra;
    for (const TaskSpec& spec : specs)
        for (const TaskId dependency : spec.after) ++extra[dependency];
    Batch result;
    result.ids.reserve(count);

    std::lock_guard lock(mutex_);
    // 2. Checks against the scheduler's state.
    if (phase_ != Phase::running) return refused(Refusal::shut_down, 0);
    for (std::size_t i = 0; i < count; ++i)
        if (const Refusal refusal = check_existing(specs[i]); refusal != Refusal::none)
            return refused(refusal, i);

    // 3. Allocate everything else, still changing nothing anyone can see: the new records
    // (in a map of their own, with their queue nodes and their in-batch dependents), and
    // room in each existing dependency's list of dependents. reserve changes only capacity.
    const TaskId first = next_id_;
    std::map<TaskId, Record> fresh;
    for (std::size_t i = 0; i < count; ++i)
        fresh.try_emplace(first + i).first->second.slot = new_slot();
    for (std::size_t i = 0; i < count; ++i)
        for (const std::size_t j : specs[i].after_spec)
            fresh.find(first + j)->second.dependents.push_back(first + i);
    for (const auto& [dependency, more] : extra) {
        std::vector<TaskId>& list = record(dependency).dependents;
        list.reserve(list.size() + more);
    }

    // 4. Commit. Nothing below allocates or throws: swap, push_back into reserved room,
    // and merge (which moves the nodes of `fresh` into records_ without copying them).
    for (std::size_t i = 0; i < count; ++i) {
        const TaskSpec& spec = specs[i];
        Record& rec = fresh.find(first + i)->second;
        rec.task.swap(specs[i].task);
        rec.delay = spec.delay;
        rec.period = spec.period;
        rec.retry = spec.retry;
        rec.unmet = static_cast<int>(spec.after_spec.size());
        for (const TaskId dependency : spec.after) {
            Record& dep = record(dependency);
            if (dep.state == TaskState::succeeded) continue;  // already met
            dep.dependents.push_back(first + i);
            ++rec.unmet;
        }
    }
    records_.merge(fresh);
    next_id_ += count;
    const TimePoint now = clock_.now();
    for (std::size_t i = 0; i < count; ++i) {
        Record& rec = record(first + i);
        if (rec.unmet == 0) {
            rec.planned = now + rec.delay;
            make_due(rec, first + i, rec.planned);
        } else {
            rec.state = TaskState::waiting;
        }
        result.ids.push_back(first + i);
    }
    return result;
}
// [/snippet:schedule-all]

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
    const TaskId id = node.value().id;
    Record& rec = record(id);
    rec.slot = std::move(node);  // kept for a repeat or a retry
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

    if (finish_run(rec, id, error)) {
        rec.task.swap(task);  // hand the callable back for the next run
    } else {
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

// [snippet:finish-run]
// Decides what follows a run: a retry, the next periodic run, or a final state, and what that
// means for the tasks waiting for this one. Returns true if the task will run again. Nothing
// is retried or repeated once cancel was called during the run or shutdown has begun. The
// caller holds the lock.
bool Scheduler::finish_run(Record& rec, TaskId id, const std::exception_ptr& error) noexcept {
    const TimePoint now = clock_.now();
    const bool may_go_on = !rec.cancel_requested && phase_ == Phase::running;
    if (error) {
        rec.error = error;
        ++rec.failures;
        if (may_go_on && rec.retries_used < rec.retry.max_retries) {
            // A retry counts from the failure, not from the planned time: the point is to give
            // whatever failed time to recover.
            ++rec.retries_used;
            make_due(rec, id, now + backoff(rec.retry, rec.retries_used));
            return true;
        }
        rec.state = TaskState::failed;  // failed for good
        cancel_dependents(id, CancelReason::dependency_failed);
        return false;
    }
    rec.retries_used = 0;  // a success ends a run of failures
    if (rec.period == Duration::zero()) {
        rec.state = TaskState::succeeded;
        release_dependents(rec);
        return false;
    }
    if (!may_go_on) {
        // A periodic task has no dependents (refused at schedule time), so there is no one to
        // tell.
        rec.state = TaskState::cancelled;
        rec.reason = rec.cancel_requested ? CancelReason::by_request : CancelReason::shutdown;
        return false;
    }
    // The next run keeps the beat of the planned times, even if this run was a retry.
    rec.planned = next_slot(rec.planned, rec.period, now);
    make_due(rec, id, rec.planned);
    return true;
}
// [/snippet:finish-run]

// [snippet:release]
// A run-once task has succeeded. Each task waiting for it now has one dependency fewer; one
// with none left is ready, and is queued `delay` from now. A task that is no longer waiting
// (it was cancelled meanwhile) is skipped. Several dependencies can finish at the same moment
// on different workers, but each finish runs here under the lock, one after another, so the
// count reaches zero exactly once. The caller holds the lock.
void Scheduler::release_dependents(const Record& rec) noexcept {
    const TimePoint now = clock_.now();
    for (const TaskId user_id : rec.dependents) {
        Record& user = record(user_id);
        if (user.state != TaskState::waiting) continue;
        if (--user.unmet == 0) {
            user.planned = now + user.delay;
            make_due(user, user_id, user.planned);
        }
    }
}
// [/snippet:release]

// [snippet:cancel-dependents]
// `root` has failed for good or been cancelled, so every task waiting for it, directly or
// through other waiting tasks, can never run: cancel them all. The first ring gets `reason`
// (dependency_failed or dependency_cancelled), those further out dependency_cancelled, and
// each records as `cause` the dependency that ended it.
//
// It must not allocate (it runs inside a worker, where a std::bad_alloc could not be
// reported), and it must not recurse (a chain of 100,000 tasks would overflow the stack). So
// the list of tasks still to visit is threaded through the records themselves: each holds the
// id of the next one in next_to_cancel, and `todo` is the head of the list. A task is marked
// cancelled when it is added, so it is never added twice. The caller holds the lock.
void Scheduler::cancel_dependents(TaskId root, CancelReason reason) noexcept {
    TaskId todo = 0;  // 0: the list is empty
    auto cancel_users_of = [&](TaskId ended, CancelReason why) {
        for (const TaskId user_id : record(ended).dependents) {
            Record& user = record(user_id);
            if (user.state != TaskState::waiting) continue;  // already cancelled
            user.state = TaskState::cancelled;
            user.reason = why;
            user.cause = ended;
            user.next_to_cancel = todo;  // push onto the front of the list
            todo = user_id;
        }
    };
    cancel_users_of(root, reason);
    while (todo != 0) {
        const TaskId next = todo;
        todo = record(next).next_to_cancel;  // pop the front
        cancel_users_of(next, CancelReason::dependency_cancelled);
    }
}
// [/snippet:cancel-dependents]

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
        case TaskState::waiting:
        case TaskState::pending:
            if (rec.state == TaskState::pending) {
                rec.slot = queue_.extract(rec.where);  // out of the queue; it keeps its node
            }
            rec.state = TaskState::cancelled;
            rec.reason = CancelReason::by_request;
            doomed.swap(rec.task);
            cancel_dependents(id, CancelReason::dependency_cancelled);
            changed_.notify_all();  // a due task may have left the queue: we may be idle now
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
    phase_ = Phase::stopping;  // from here on, schedule refuses and nothing is rescheduled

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
    // Waiting tasks are not due, so they are cancelled under either policy. A dependency that
    // succeeds during the drain therefore releases no one.
    for (auto& entry : records_) {
        Record& rec = entry.second;
        if (rec.state != TaskState::waiting) continue;
        rec.state = TaskState::cancelled;
        rec.reason = CancelReason::shutdown;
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
        result.failures = rec.failures;
        result.reason = rec.reason;
        result.cause = rec.cause;
        error = rec.error;  // copying an exception_ptr only adds a reference
    }
    // Build the text outside the lock: it allocates, and other threads need not wait for it.
    result.error = message_of(error);
    return result;
}

void Scheduler::wait_until_idle() {
    if (on_worker_thread()) throw std::logic_error("wait_until_idle called from a task");
    std::unique_lock lock(mutex_);
    // idle() is checked with the lock held, and everything that can make it true (a run
    // ending, a task leaving the queue) changes state and notifies changed_ under the same
    // lock, so this cannot miss its wake-up.
    changed_.wait(lock, [this] { return idle(); });
}

// True when no task is running and the front of the queue (if any) is not yet due. Waiting
// tasks do not count: they are not due until their dependencies succeed. The caller holds the
// lock.
bool Scheduler::idle() const {
    return running_ == 0 && (queue_.empty() || queue_.begin()->due > clock_.now());
}

bool Scheduler::on_worker_thread() const {
    return std::find(worker_ids_.begin(), worker_ids_.end(), std::this_thread::get_id()) !=
           worker_ids_.end();
}

// Every id in the queue, and every id the scheduler looks up internally, has a record.
Scheduler::Record& Scheduler::record(TaskId id) { return records_.find(id)->second; }

}  // namespace sched
