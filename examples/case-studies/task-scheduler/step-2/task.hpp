#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "clock.hpp"

namespace sched {

// [snippet:task-types]
// A task is any callable that takes nothing and returns nothing. The scheduler keeps it in a
// std::function, which owns a copy of the callable (and so of everything a lambda captured).
// std::function needs a copyable callable; C++23's std::move_only_function would also take a
// move-only one, such as a lambda that captures a std::unique_ptr.
using Task = std::function<void()>;

// Each scheduled task gets a number, 1, 2, 3, ... in the order they were accepted.
// 0 means "no task".
using TaskId = std::uint64_t;

// Where a task is in its life:
//   waiting    not yet in the queue: some of its dependencies have not succeeded yet
//   pending    in the queue, waiting for its due time (a first run, a repeat, or a retry)
//   running    a worker is running it now
//   succeeded  a run-once task whose run returned normally (final)
//   failed     a run threw and no retry is left; the task never runs again (final)
//   cancelled  it will never run again; CancelReason says why (final)
// A periodic task goes pending -> running -> pending ... until it fails or is cancelled.
enum class TaskState { waiting, pending, running, succeeded, failed, cancelled };

// Why a task was cancelled. For the two dependency reasons, TaskInfo::cause names the
// dependency.
//   dependency_failed     a task it depends on failed for good
//   dependency_cancelled  a task it depends on was cancelled (for any reason but shutdown)
enum class CancelReason { none, by_request, shutdown, dependency_failed, dependency_cancelled };

// Why a schedule call refused. A refused task gets no id, and a refused batch schedules nothing.
//   bad_retry              a negative max_retries, or with retries, a backoff that is not
//                          positive or a max_backoff below first_backoff
//   unknown_dependency     no task has that id, or a batch index is out of range
//   dependency_cycle       the dependencies within a batch go round in a circle
//   periodic_dependency    a periodic task never finishes, so it cannot be waited for
//   dependency_finished    the dependency has already failed or been cancelled, so the new
//                          task could never run
enum class Refusal {
    none,
    shut_down,
    empty_task,
    negative_delay,
    bad_period,
    bad_retry,
    unknown_dependency,
    dependency_cycle,
    periodic_dependency,
    dependency_finished,
};

// What cancel did:
//   cancelled         the task was waiting or pending; it will never run, and the tasks
//                     waiting for it are cancelled too (dependency_cancelled)
//   running           a run is in progress. That run is not interrupted (a thread cannot be
//                     stopped safely from outside) and its result stands: a run-once task
//                     still ends succeeded or failed. The task never starts again: no
//                     repeat and no retry. A periodic task ends cancelled (or failed, if that
//                     last run threw).
//   already_finished  it had succeeded, failed, or been cancelled already; nothing changes
//   unknown_task      no task has that id
enum class CancelResult { cancelled, running, already_finished, unknown_task };

// What shutdown does with tasks that have not started:
//   drain    runs those already due when shutdown is called, and cancels the rest (later
//            ones, retries not yet due, and every waiting task)
//   discard  cancels them all
// Either way it waits for running tasks to finish. Nothing is rescheduled or retried after
// shutdown begins.
enum class ShutdownPolicy { drain, discard };

// [snippet:retry-policy]
// How a failed run is retried. After the k-th failure in a row (k <= max_retries), the task
// runs again first_backoff * 2^(k-1) after the failure, measured on the scheduler's clock,
// but never more than max_backoff after it. With the defaults below and max_retries = 3, the
// retries come 1, 2 and 4 seconds after each failure. The failure after the last retry is
// final. Waiting longer each time gives a struggling service room to recover, and the cap
// stops the wait from growing without limit.
struct RetryPolicy {
    int max_retries = 0;  // 0: a failure is final at once, as in step 1
    Duration first_backoff = std::chrono::seconds{1};
    Duration max_backoff = std::chrono::seconds{60};
};
// [/snippet:retry-policy]

// [snippet:task-spec]
// Everything about one task to schedule. The task becomes ready when every dependency has
// succeeded (at once if it has none); `delay` counts from that moment.
//   after       ids of tasks already scheduled
//   after_spec  positions of other specs in the same schedule_all call, so a batch can
//               describe a whole graph of tasks before any of them has an id
struct TaskSpec {
    Task task;
    Duration delay{};
    Duration period{};  // zero: run once
    std::vector<TaskId> after;
    std::vector<std::size_t> after_spec;
    RetryPolicy retry;
};
// [/snippet:task-spec]

// The answer to a schedule call: an id, or the reason it was refused.
struct Scheduled {
    TaskId id = 0;  // 0 when refused
    Refusal refusal = Refusal::none;
    [[nodiscard]] bool ok() const { return refusal == Refusal::none; }
};

// The answer to schedule_all: one id per spec, in order, or the first refusal found and the
// position of the spec it is about (and no ids).
struct Batch {
    std::vector<TaskId> ids;
    Refusal refusal = Refusal::none;
    std::size_t spec = 0;
    [[nodiscard]] bool ok() const { return refusal == Refusal::none; }
};

// A copy of what the scheduler knows about one task at the moment info() was called.
struct TaskInfo {
    TaskState state = TaskState::pending;
    int runs = 0;        // how many times a worker has started it, retries included
    int failures = 0;    // how many of those runs threw
    std::string error;   // what the latest failed run threw (kept after a successful retry)
    CancelReason reason = CancelReason::none;
    TaskId cause = 0;    // for the dependency reasons: the dependency that ended badly
};
// [/snippet:task-types]

std::string_view to_string(TaskState state);
std::string_view to_string(CancelReason reason);
std::string_view to_string(Refusal refusal);
std::string_view to_string(CancelResult result);

}  // namespace sched
