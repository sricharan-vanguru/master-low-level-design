#pragma once

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <thread>
#include <vector>

#include "clock.hpp"
#include "task.hpp"

namespace sched {

// [snippet:scheduler-api]
// Runs tasks on a fixed pool of worker threads, each when its due time on the injected clock
// arrives: once after a delay, or repeatedly with a fixed period. Step 2 adds retries of
// failed runs (RetryPolicy) and tasks that wait for other tasks to succeed (TaskSpec::after).
//
// Every public function may be called from any thread, including from inside a running task,
// except shutdown and wait_until_idle: called from a task, each would wait for the task that
// called it, so they throw std::logic_error instead.
//
// The clock must outlive the scheduler. The destructor calls shutdown(discard).
class Scheduler {
public:
    // Starts `workers` threads. Throws std::invalid_argument for 0 workers. If a thread cannot
    // start, it stops the ones that did and lets the std::system_error through.
    Scheduler(Clock& clock, std::size_t workers);
    ~Scheduler();
    Scheduler(const Scheduler&) = delete;
    Scheduler& operator=(const Scheduler&) = delete;

    // Runs `task` once, `delay` from now (0: as soon as a worker is free). Refuses an empty
    // task, a negative delay, and every task once shutdown has begun.
    [[nodiscard]] Scheduled schedule_once(Duration delay, Task task);

    // Runs `task` first `first_delay` from now, then every `period`, measured from the planned
    // time of each run, not from when it finished (see next_slot in the .cpp). Refuses what
    // schedule_once refuses, and a period that is zero or negative.
    [[nodiscard]] Scheduled schedule_every(Duration first_delay, Duration period, Task task);

    // Schedules one task with every option (retries, dependencies on tasks already
    // scheduled). It is schedule_all with a batch of one, and refuses what that refuses.
    [[nodiscard]] Scheduled schedule(TaskSpec spec);

    // Schedules several tasks at once, all or nothing, so they can depend on each other
    // through after_spec. Refuses (with the position of the first bad spec) anything the
    // calls above refuse, a bad RetryPolicy, an unknown dependency, a periodic dependency, a
    // dependency that has already failed or been cancelled, and a cycle. If it throws
    // (std::bad_alloc), nothing was scheduled and the scheduler is unchanged.
    [[nodiscard]] Batch schedule_all(std::vector<TaskSpec> specs);

    // What happens depends on the task's state; see CancelResult.
    CancelResult cancel(TaskId id);

    // From the moment it is called, every schedule is refused with Refusal::shut_down. Tasks
    // that have not started are run or cancelled as `policy` says, running tasks finish, and
    // every worker thread is joined before it returns, so no task runs after it returns. A
    // second call waits for the first to finish, then returns; its policy is ignored.
    void shutdown(ShutdownPolicy policy);

    // False once shutdown has begun.
    [[nodiscard]] bool accepting() const;

    // A snapshot of one task, or nullopt if no task has that id.
    [[nodiscard]] std::optional<TaskInfo> info(TaskId id) const;

    // Blocks until no task is running and none is due; by then the callable of every task
    // whose last run has ended has been destroyed. A test moves a ManualClock and then calls
    // this, instead of sleeping and hoping the workers have finished.
    void wait_until_idle();
    // [/snippet:scheduler-api]

private:
    // [snippet:queue]
    // One entry of the queue: "run task `id` at `due`". `seq` is a counter given out each time
    // an entry is added, so entries due at the same time run in the order they were queued,
    // not in an order that changes from run to run.
    struct QueueKey {
        TimePoint due;
        std::uint64_t seq = 0;
        TaskId id = 0;

        friend bool operator<(const QueueKey& a, const QueueKey& b) {
            if (a.due != b.due) return a.due < b.due;
            return a.seq < b.seq;  // seq is unique, so no two keys are equal
        }
    };

    // The priority queue: a std::set kept sorted by (due, seq), so begin() is the next task to
    // run. std::priority_queue would give the front too, but it cannot remove an entry from the
    // middle, which cancel needs; a set can, in O(log n). With extract and insert, a node can
    // also leave the set and go back in later without being freed and allocated again.
    using Queue = std::set<QueueKey>;
    // [/snippet:queue]

    // [snippet:record]
    // Everything about one task. Records live in a std::map by id and are never removed, so a
    // Record& stays valid while the lock is released: a map never moves its elements.
    //
    // Who owns the callable: the record, except during a run, when the worker running it holds
    // it. When a task will never run again, the worker (after the last run) or cancel destroys
    // the callable with the lock released. Tasks cancelled by shutdown or because of a
    // dependency keep theirs until the scheduler is destroyed.
    //
    // Everything a record will ever need is allocated when the task is scheduled, including its
    // queue node and room in each dependency's `dependents`. After that, running, retrying,
    // releasing and cancelling tasks never allocate, so they cannot fail half-way.
    struct Record {
        Task task;
        Duration delay{};                // counts from the moment the task is ready
        Duration period{};               // zero for a run-once task
        RetryPolicy retry;
        TaskState state = TaskState::pending;
        int runs = 0;
        int failures = 0;
        int retries_used = 0;            // failed runs since the last success
        TimePoint planned;               // periodic: the planned time of the current run
        std::exception_ptr error;        // what the latest failed run threw; null if none
        CancelReason reason = CancelReason::none;
        TaskId cause = 0;                // the dependency behind a dependency reason
        bool cancel_requested = false;   // cancel() was called during a run
        int unmet = 0;                   // dependencies that have not succeeded yet
        std::vector<TaskId> dependents;  // tasks that wait for this one
        TaskId next_to_cancel = 0;       // link in cancel_dependents' list; 0 ends it
        Queue::node_type slot;           // the task's queue node, kept here while not queued
        Queue::iterator where;           // its entry in queue_; valid only while pending
    };
    // [/snippet:record]

    enum class Phase { running, stopping, stopped };

    [[nodiscard]] Refusal check_existing(const TaskSpec& spec);
    static Queue::node_type new_slot();
    void make_due(Record& rec, TaskId id, TimePoint due) noexcept;
    [[nodiscard]] bool finish_run(Record& rec, TaskId id, const std::exception_ptr& error) noexcept;
    void release_dependents(const Record& rec) noexcept;
    void cancel_dependents(TaskId root, CancelReason reason) noexcept;
    void work() noexcept;
    void run_front(std::unique_lock<std::mutex>& lock) noexcept;
    void time_moved() noexcept;
    [[nodiscard]] bool idle() const;
    [[nodiscard]] bool on_worker_thread() const;
    [[nodiscard]] Record& record(TaskId id);

    // [snippet:members]
    // mutex_ guards every member below it except the last three: waker_id_, worker_ids_ and
    // threads_ are written only by the constructor, before any other thread can use the
    // scheduler, and threads_ is joined only by the one thread that runs shutdown's work.
    // One mutex for the whole scheduler is simple and enough here: the lock is held only for
    // short bookkeeping, never while a task runs.
    Clock& clock_;
    mutable std::mutex mutex_;
    std::condition_variable wake_;     // workers sleep here: "the queue or the time changed"
    std::condition_variable changed_;  // wait_until_idle and a second shutdown sleep here:
                                       // "a run ended or a task left the queue"
    Phase phase_ = Phase::running;
    std::map<TaskId, Record> records_;
    Queue queue_;
    TaskId next_id_ = 1;
    std::uint64_t next_seq_ = 0;
    int running_ = 0;                  // tasks being run right now
    std::uint64_t waker_id_ = 0;
    std::vector<std::thread::id> worker_ids_;
    // Declared last, so it is destroyed first. By then shutdown has joined every thread.
    std::vector<std::jthread> threads_;
    // [/snippet:members]
};

}  // namespace sched
