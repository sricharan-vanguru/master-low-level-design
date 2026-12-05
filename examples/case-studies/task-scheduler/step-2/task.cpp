#include "task.hpp"

namespace sched {

std::string_view to_string(TaskState state) {
    switch (state) {
        case TaskState::waiting: return "waiting";
        case TaskState::pending: return "pending";
        case TaskState::running: return "running";
        case TaskState::succeeded: return "succeeded";
        case TaskState::failed: return "failed";
        case TaskState::cancelled: return "cancelled";
    }
    return "?";
}

std::string_view to_string(CancelReason reason) {
    switch (reason) {
        case CancelReason::none: return "none";
        case CancelReason::by_request: return "by request";
        case CancelReason::shutdown: return "shutdown";
        case CancelReason::dependency_failed: return "dependency failed";
        case CancelReason::dependency_cancelled: return "dependency cancelled";
    }
    return "?";
}

std::string_view to_string(Refusal refusal) {
    switch (refusal) {
        case Refusal::none: return "none";
        case Refusal::shut_down: return "shut down";
        case Refusal::empty_task: return "empty task";
        case Refusal::negative_delay: return "negative delay";
        case Refusal::bad_period: return "period not positive";
        case Refusal::bad_retry: return "bad retry policy";
        case Refusal::unknown_dependency: return "unknown dependency";
        case Refusal::dependency_cycle: return "dependency cycle";
        case Refusal::periodic_dependency: return "periodic dependency";
        case Refusal::dependency_finished: return "dependency already failed or cancelled";
    }
    return "?";
}

std::string_view to_string(CancelResult result) {
    switch (result) {
        case CancelResult::cancelled: return "cancelled";
        case CancelResult::running: return "running";
        case CancelResult::already_finished: return "already finished";
        case CancelResult::unknown_task: return "unknown task";
    }
    return "?";
}

}  // namespace sched
