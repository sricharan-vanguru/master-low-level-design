#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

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
//   pending    in the queue, waiting for its due time
//   running    a worker is running it now
//   succeeded  a run-once task whose run returned normally (final)
//   failed     a run threw; the task never runs again (final)
//   cancelled  it will never run again; CancelReason says why (final)
// A periodic task goes pending -> running -> pending ... until it fails or is cancelled.
enum class TaskState { pending, running, succeeded, failed, cancelled };

enum class CancelReason { none, by_request, shutdown };

// Why schedule_once or schedule_every refused a task. A refused task gets no id.
enum class Refusal { none, shut_down, empty_task, negative_delay, bad_period };

// What cancel did:
//   cancelled         the task was pending; it will never run
//   running           a run is in progress. That run is not interrupted (a thread cannot be
//                     stopped safely from outside) and its result stands: a run-once task
//                     still ends succeeded or failed. The task never starts again, so a
//                     periodic task is not rescheduled and ends cancelled (or failed, if
//                     that last run threw).
//   already_finished  it had succeeded, failed, or been cancelled already; nothing changes
//   unknown_task      no task has that id
enum class CancelResult { cancelled, running, already_finished, unknown_task };

// What shutdown does with tasks that have not started:
//   drain    runs those already due when shutdown is called, and cancels the later ones
//   discard  cancels them all
// Either way it waits for running tasks to finish, and periodic tasks are not rescheduled.
enum class ShutdownPolicy { drain, discard };

// The answer to a schedule call: an id, or the reason it was refused.
struct Scheduled {
    TaskId id = 0;  // 0 when refused
    Refusal refusal = Refusal::none;
    [[nodiscard]] bool ok() const { return refusal == Refusal::none; }
};

// A copy of what the scheduler knows about one task at the moment info() was called.
struct TaskInfo {
    TaskState state = TaskState::pending;
    int runs = 0;        // how many times a worker has started it
    std::string error;   // what the failed run threw (its what() text), or empty
    CancelReason reason = CancelReason::none;
};
// [/snippet:task-types]

std::string_view to_string(TaskState state);
std::string_view to_string(CancelReason reason);
std::string_view to_string(Refusal refusal);
std::string_view to_string(CancelResult result);

}  // namespace sched
