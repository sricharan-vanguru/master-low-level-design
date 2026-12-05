// Step 1 tests: run-once and periodic tasks, the order of the queue, cancellation, failures,
// shutdown, and the clock. Tests are named after the acceptance criteria on the CS-11 page
// (ac_<group>_<number>). Group 12, two races forced into their worst order, is listed on the
// page with the change (step 2), where it was first written; it tests code that step 2 did
// not change, so it is here too, unchanged. Every test starts real worker threads, and groups
// 8 and 12 add threads of their own, so the CMake label `concurrency` makes the tsan preset
// run this file. No test sleeps: each one moves a ManualClock and then waits on the scheduler
// or on a std::latch.

#include <atomic>
#include <chrono>
#include <cstddef>
#include <latch>
#include <memory>
#include <mutex>
#include <ostream>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "clock.hpp"
#include "lld_test.hpp"
#include "scheduler.hpp"

using namespace sched;
using namespace std::chrono;

namespace sched {
std::ostream& operator<<(std::ostream& out, TaskState state) { return out << to_string(state); }
std::ostream& operator<<(std::ostream& out, CancelReason reason) { return out << to_string(reason); }
std::ostream& operator<<(std::ostream& out, Refusal refusal) { return out << to_string(refusal); }
std::ostream& operator<<(std::ostream& out, CancelResult result) { return out << to_string(result); }
}  // namespace sched

namespace {

// [snippet:world]
// A manual clock and a scheduler on it, declared in that order so the scheduler (which uses
// the clock) is destroyed first. advance moves the clock and waits until every task now due
// has run: that replaces "sleep and hope".
struct World {
    ManualClock clock;
    Scheduler scheduler;

    explicit World(std::size_t workers = 1) : scheduler(clock, workers) {}

    void advance(Duration step) {
        clock.advance(step);
        scheduler.wait_until_idle();
    }
    [[nodiscard]] TaskInfo info(TaskId id) const { return scheduler.info(id).value(); }
    [[nodiscard]] long long now() const {
        return duration_cast<seconds>(clock.now().time_since_epoch()).count();
    }
};
// [/snippet:world]

// What tasks write down, from any worker thread. The test reads it after wait_until_idle or
// shutdown has returned; the mutex makes those reads safe whatever the timing.
class Log {
public:
    void add(std::string line) {
        std::lock_guard lock(mutex_);
        lines_.push_back(std::move(line));
    }
    [[nodiscard]] std::vector<std::string> lines() const {
        std::lock_guard lock(mutex_);
        return lines_;
    }

private:
    mutable std::mutex mutex_;
    std::vector<std::string> lines_;
};

std::string joined(const std::vector<std::string>& lines) {
    std::string result;
    for (const std::string& line : lines) result += (result.empty() ? "" : " ") + line;
    return result;
}

// A task that blocks its worker until shutdown has begun, so a test can make other tasks due
// while the only worker is busy, and shut down at a moment it controls. It spins rather than
// sleeps, and does not depend on how long anything takes.
// [snippet:blocker]
Task blocker(Scheduler& scheduler, std::latch& started) {
    return [&scheduler, &started] {
        started.count_down();
        while (scheduler.accepting()) std::this_thread::yield();
    };
}
// [/snippet:blocker]

}  // namespace

// 1. Scheduling

LLD_TEST(ac_1_1_a_run_once_task_runs_once_when_its_delay_has_passed) {
    World w;
    std::atomic<int> runs{0};
    const Scheduled task = w.scheduler.schedule_once(5s, [&] { ++runs; });
    LLD_CHECK(task.ok());
    LLD_CHECK_EQ(task.id, TaskId{1});
    w.advance(4s);
    LLD_CHECK_EQ(runs.load(), 0);
    LLD_CHECK_EQ(w.info(task.id).state, TaskState::pending);
    w.advance(1s);
    LLD_CHECK_EQ(runs.load(), 1);
    LLD_CHECK_EQ(w.info(task.id).state, TaskState::succeeded);
    LLD_CHECK_EQ(w.info(task.id).runs, 1);
    w.advance(100s);
    LLD_CHECK_EQ(runs.load(), 1);
}

LLD_TEST(ac_1_2_a_zero_delay_task_runs_without_moving_the_clock) {
    World w;
    std::atomic<int> runs{0};
    const TaskId id = w.scheduler.schedule_once(0s, [&] { ++runs; }).id;
    w.scheduler.wait_until_idle();
    LLD_CHECK_EQ(runs.load(), 1);
    LLD_CHECK_EQ(w.info(id).state, TaskState::succeeded);
}

LLD_TEST(ac_1_3_a_periodic_task_runs_at_each_planned_time) {
    World w;
    Log log;
    const TaskId id =
        w.scheduler.schedule_every(5s, 10s, [&] { log.add(std::to_string(w.now())); }).id;
    for (int i = 0; i < 6; ++i) w.advance(5s);  // up to t=30
    LLD_CHECK_EQ(joined(log.lines()), std::string("5 15 25"));
    LLD_CHECK_EQ(w.info(id).state, TaskState::pending);
    LLD_CHECK_EQ(w.info(id).runs, 3);
}

LLD_TEST(ac_1_4_a_bad_request_is_refused_with_a_reason_and_gets_no_id) {
    World w;
    const Task noop = [] {};
    LLD_CHECK_EQ(w.scheduler.schedule_once(1s, Task{}).refusal, Refusal::empty_task);
    LLD_CHECK_EQ(w.scheduler.schedule_once(-1s, noop).refusal, Refusal::negative_delay);
    LLD_CHECK_EQ(w.scheduler.schedule_every(1s, 0s, noop).refusal, Refusal::bad_period);
    LLD_CHECK_EQ(w.scheduler.schedule_every(1s, -5s, noop).refusal, Refusal::bad_period);
    LLD_CHECK_EQ(w.scheduler.schedule_every(-1s, 5s, noop).refusal, Refusal::negative_delay);
    LLD_CHECK_EQ(w.scheduler.schedule_every(1s, 5s, Task{}).refusal, Refusal::empty_task);
    LLD_CHECK_EQ(w.scheduler.schedule_once(-1s, noop).id, TaskId{0});
    // The refusals used up no ids.
    LLD_CHECK_EQ(w.scheduler.schedule_once(1s, noop).id, TaskId{1});
    LLD_CHECK(!w.scheduler.info(2).has_value());
}

LLD_TEST(ac_1_5_ids_count_up_and_an_unknown_id_has_no_info) {
    World w;
    for (TaskId expected = 1; expected <= 5; ++expected)
        LLD_CHECK_EQ(w.scheduler.schedule_once(1s, [] {}).id, expected);
    LLD_CHECK(!w.scheduler.info(0).has_value());
    LLD_CHECK(!w.scheduler.info(6).has_value());
}

LLD_TEST(ac_1_6_zero_workers_is_refused) {
    ManualClock clock;
    LLD_CHECK_THROWS(Scheduler(clock, 0), std::invalid_argument);
}

// 2. Order of the queue

LLD_TEST(ac_2_1_the_earliest_due_time_runs_first_whatever_the_order_of_scheduling) {
    World w;
    Log log;
    static_cast<void>(w.scheduler.schedule_once(3s, [&] { log.add("c"); }));
    static_cast<void>(w.scheduler.schedule_once(1s, [&] { log.add("a"); }));
    static_cast<void>(w.scheduler.schedule_once(2s, [&] { log.add("b"); }));
    w.advance(5s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("a b c"));
}

LLD_TEST(ac_2_2_tasks_due_at_the_same_time_run_in_the_order_they_were_scheduled) {
    World w;
    Log log;
    for (const char* name : {"1", "2", "3"})
        static_cast<void>(w.scheduler.schedule_once(2s, [&log, name] { log.add(name); }));
    w.advance(1s);
    // Due at 2s like the others, but queued later, so it runs after them.
    static_cast<void>(w.scheduler.schedule_once(1s, [&log] { log.add("4"); }));
    w.advance(1s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("1 2 3 4"));
}

LLD_TEST(ac_2_3_a_task_can_call_the_scheduler_because_no_lock_is_held_while_it_runs) {
    World w;
    Log log;
    TaskId follow_up = 0;
    const TaskId first = w.scheduler.schedule_once(1s, [&] {
        // Each of these calls takes the scheduler's lock. If the worker held it while running
        // this task, the first call would deadlock.
        log.add(std::string(to_string(w.scheduler.info(1).value().state)));
        follow_up = w.scheduler.schedule_once(1s, [&] { log.add("follow-up"); }).id;
    }).id;
    w.advance(1s);
    LLD_CHECK_EQ(w.info(first).state, TaskState::succeeded);
    LLD_CHECK_EQ(follow_up, TaskId{2});
    w.advance(1s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("running follow-up"));
}

// 3. Periodic timing

// [snippet:timing-tests]
LLD_TEST(ac_3_1_the_next_run_is_planned_from_the_planned_time_not_the_finish_time) {
    World w;
    Log log;
    // Each run "takes" 3 seconds: the task moves the clock itself while it runs.
    static_cast<void>(w.scheduler.schedule_every(10s, 10s, [&] {
        log.add(std::to_string(w.now()));
        w.clock.advance(3s);
    }));
    w.advance(10s);  // runs at 10, finishes at 13
    LLD_CHECK_EQ(w.now(), 13LL);
    w.advance(7s);   // t=20: due again (planned 10 + 10), not at 23
    w.advance(7s);   // t=30 (the run at 20 moved the clock to 23)
    LLD_CHECK_EQ(joined(log.lines()), std::string("10 20 30"));
}

LLD_TEST(ac_3_2_missed_runs_are_skipped_not_run_back_to_back) {
    World w;
    std::atomic<int> runs{0};
    const TaskId id = w.scheduler.schedule_every(10s, 10s, [&] { ++runs; }).id;
    w.advance(35s);  // planned 10, 20, 30 have all passed: one late run
    LLD_CHECK_EQ(runs.load(), 1);
    w.advance(4s);   // t=39: the next run is planned at 40, not 45
    LLD_CHECK_EQ(runs.load(), 1);
    w.advance(1s);
    LLD_CHECK_EQ(runs.load(), 2);
    LLD_CHECK_EQ(w.info(id).runs, 2);
}

LLD_TEST(ac_3_3_a_periodic_task_never_overlaps_itself) {
    World w(4);
    std::atomic<int> inside{0};
    std::atomic<int> most{0};
    std::atomic<int> runs{0};
    static_cast<void>(w.scheduler.schedule_every(1s, 1s, [&] {
        const int now_inside = ++inside;
        if (now_inside > most) most = now_inside;
        // While this run is in progress, move the clock past several more planned times.
        // Three idle workers are free, but the next run is queued only after this one ends.
        if (++runs == 1) w.clock.advance(5s);
        --inside;
    }));
    w.advance(1s);
    w.advance(1s);
    LLD_CHECK_EQ(most.load(), 1);
    LLD_CHECK_EQ(runs.load(), 2);
}
// [/snippet:timing-tests]

// 4. Cancellation

LLD_TEST(ac_4_1_a_task_cancelled_before_it_starts_never_runs) {
    World w;
    std::atomic<int> runs{0};
    const TaskId id = w.scheduler.schedule_once(5s, [&] { ++runs; }).id;
    LLD_CHECK_EQ(w.scheduler.cancel(id), CancelResult::cancelled);
    w.advance(10s);
    LLD_CHECK_EQ(runs.load(), 0);
    LLD_CHECK_EQ(w.info(id).state, TaskState::cancelled);
    LLD_CHECK_EQ(w.info(id).reason, CancelReason::by_request);
    LLD_CHECK_EQ(w.info(id).runs, 0);
}

// [snippet:cancel-tests]
LLD_TEST(ac_4_2_a_periodic_task_cancelled_while_running_finishes_that_run_and_stops) {
    World w;
    std::atomic<int> runs{0};
    CancelResult answer = CancelResult::unknown_task;
    TaskId id = 0;
    id = w.scheduler.schedule_every(1s, 1s, [&] {
        ++runs;
        answer = w.scheduler.cancel(id);  // cancel itself, in the middle of its run
    }).id;
    w.advance(1s);
    LLD_CHECK_EQ(answer, CancelResult::running);
    LLD_CHECK_EQ(w.info(id).state, TaskState::cancelled);
    LLD_CHECK_EQ(w.info(id).reason, CancelReason::by_request);
    w.advance(10s);
    LLD_CHECK_EQ(runs.load(), 1);
}

LLD_TEST(ac_4_3_a_run_once_task_cancelled_while_running_keeps_its_result) {
    World w;
    TaskId good = 0;
    TaskId bad = 0;
    good = w.scheduler.schedule_once(1s, [&] { static_cast<void>(w.scheduler.cancel(good)); }).id;
    bad = w.scheduler.schedule_once(1s, [&] {
        static_cast<void>(w.scheduler.cancel(bad));
        throw std::runtime_error("broke after cancel");
    }).id;
    w.advance(1s);
    LLD_CHECK_EQ(w.info(good).state, TaskState::succeeded);
    LLD_CHECK_EQ(w.info(bad).state, TaskState::failed);
    LLD_CHECK_EQ(w.info(bad).error, std::string("broke after cancel"));
}
// [/snippet:cancel-tests]

LLD_TEST(ac_4_4_cancel_reports_finished_and_unknown_tasks_and_changes_nothing) {
    World w;
    const TaskId done = w.scheduler.schedule_once(0s, [] {}).id;
    const TaskId broken = w.scheduler.schedule_once(0s, [] { throw std::runtime_error("x"); }).id;
    w.scheduler.wait_until_idle();
    LLD_CHECK_EQ(w.scheduler.cancel(done), CancelResult::already_finished);
    LLD_CHECK_EQ(w.scheduler.cancel(broken), CancelResult::already_finished);
    LLD_CHECK_EQ(w.scheduler.cancel(99), CancelResult::unknown_task);
    LLD_CHECK_EQ(w.info(done).state, TaskState::succeeded);
    LLD_CHECK_EQ(w.info(broken).state, TaskState::failed);
}

LLD_TEST(ac_4_5_cancelling_twice_is_harmless) {
    World w;
    const TaskId id = w.scheduler.schedule_once(1s, [] {}).id;
    LLD_CHECK_EQ(w.scheduler.cancel(id), CancelResult::cancelled);
    LLD_CHECK_EQ(w.scheduler.cancel(id), CancelResult::already_finished);
    LLD_CHECK_EQ(w.info(id).reason, CancelReason::by_request);
}

LLD_TEST(ac_4_6_a_periodic_task_cancelled_between_runs_never_runs_again) {
    World w;
    std::atomic<int> runs{0};
    const TaskId id = w.scheduler.schedule_every(1s, 1s, [&] { ++runs; }).id;
    w.advance(1s);
    w.advance(1s);
    LLD_CHECK_EQ(w.scheduler.cancel(id), CancelResult::cancelled);
    w.advance(10s);
    LLD_CHECK_EQ(runs.load(), 2);
    LLD_CHECK_EQ(w.info(id).state, TaskState::cancelled);
}

// [snippet:callable-test]
LLD_TEST(ac_4_7_a_finished_task_frees_its_callable_at_once_with_no_lock_held) {
    World w;
    // The destructor of this object calls the scheduler, which takes the scheduler's lock.
    // Each lambda below holds the only copy of its shared_ptr (the test keeps a weak_ptr,
    // which does not keep the object alive), so the destructor runs exactly when the scheduler
    // destroys the callable. Were that done with the lock held, accepting() would lock a mutex
    // its own thread already holds: undefined behaviour, in practice a hang that the test
    // runner's time limit reports.
    struct CallsBack {
        Scheduler* scheduler;
        ~CallsBack() { static_cast<void>(scheduler->accepting()); }
    };
    auto ran = std::make_shared<CallsBack>(CallsBack{&w.scheduler});
    auto cancelled = std::make_shared<CallsBack>(CallsBack{&w.scheduler});
    const std::weak_ptr<CallsBack> ran_alive = ran;
    const std::weak_ptr<CallsBack> cancelled_alive = cancelled;
    static_cast<void>(w.scheduler.schedule_once(1s, [held = std::move(ran)] {}));
    const TaskId id = w.scheduler.schedule_once(5s, [held = std::move(cancelled)] {}).id;
    LLD_CHECK(!ran_alive.expired());  // the scheduler holds the only copy
    LLD_CHECK_EQ(w.scheduler.cancel(id), CancelResult::cancelled);
    LLD_CHECK(cancelled_alive.expired());  // cancel destroyed it before returning
    w.advance(1s);
    LLD_CHECK(ran_alive.expired());  // the worker destroyed it after the run
}
// [/snippet:callable-test]

// 5. Failures

LLD_TEST(ac_5_1_a_task_that_throws_is_recorded_as_failed_with_its_message) {
    World w;
    const TaskId id = w.scheduler.schedule_once(1s, [] { throw std::runtime_error("disk full"); }).id;
    w.advance(1s);
    const TaskInfo info = w.info(id);
    LLD_CHECK_EQ(info.state, TaskState::failed);
    LLD_CHECK_EQ(info.error, std::string("disk full"));
    LLD_CHECK_EQ(info.runs, 1);
}

LLD_TEST(ac_5_2_the_worker_survives_a_throw_and_runs_the_next_task) {
    World w;  // one worker: if the throw had killed it, nothing else could run
    std::atomic<int> runs{0};
    static_cast<void>(w.scheduler.schedule_once(1s, [] { throw std::logic_error("bug"); }));
    const TaskId next = w.scheduler.schedule_once(2s, [&] { ++runs; }).id;
    w.advance(2s);
    LLD_CHECK_EQ(runs.load(), 1);
    LLD_CHECK_EQ(w.info(next).state, TaskState::succeeded);
}

LLD_TEST(ac_5_3_a_throw_of_something_that_is_not_an_exception_is_recorded_too) {
    World w;
    const TaskId id = w.scheduler.schedule_once(1s, [] { throw 42; }).id;
    w.advance(1s);
    LLD_CHECK_EQ(w.info(id).state, TaskState::failed);
    LLD_CHECK_EQ(w.info(id).error, std::string("unknown exception"));
}

LLD_TEST(ac_5_4_a_periodic_task_that_throws_is_not_rescheduled) {
    World w;
    std::atomic<int> runs{0};
    const TaskId id = w.scheduler.schedule_every(1s, 1s, [&] {
        if (++runs == 2) throw std::runtime_error("second run broke");
    }).id;
    w.advance(1s);
    w.advance(1s);
    w.advance(5s);
    LLD_CHECK_EQ(runs.load(), 2);
    LLD_CHECK_EQ(w.info(id).state, TaskState::failed);
    LLD_CHECK_EQ(w.info(id).error, std::string("second run broke"));
}

// 6. Shutdown

// [snippet:shutdown-tests]
LLD_TEST(ac_6_1_discard_cancels_every_task_not_started_and_waits_for_the_running_one) {
    World w;
    std::latch started(1);
    std::atomic<int> runs{0};
    const TaskId busy = w.scheduler.schedule_once(0s, blocker(w.scheduler, started)).id;
    started.wait();
    const TaskId due = w.scheduler.schedule_once(1s, [&] { ++runs; }).id;
    const TaskId later = w.scheduler.schedule_once(5s, [&] { ++runs; }).id;
    const TaskId beat = w.scheduler.schedule_every(1s, 1s, [&] { ++runs; }).id;
    w.clock.advance(1s);  // `due` and `beat` are due, but the only worker is busy
    w.scheduler.shutdown(ShutdownPolicy::discard);
    LLD_CHECK_EQ(runs.load(), 0);
    LLD_CHECK_EQ(w.info(busy).state, TaskState::succeeded);  // it finished before shutdown returned
    for (const TaskId id : {due, later, beat}) {
        LLD_CHECK_EQ(w.info(id).state, TaskState::cancelled);
        LLD_CHECK_EQ(w.info(id).reason, CancelReason::shutdown);
    }
}

LLD_TEST(ac_6_2_drain_runs_the_tasks_already_due_and_cancels_the_later_ones) {
    World w;
    std::latch started(1);
    Log log;
    static_cast<void>(w.scheduler.schedule_once(0s, blocker(w.scheduler, started)));
    started.wait();
    const TaskId a = w.scheduler.schedule_once(1s, [&] { log.add("a"); }).id;
    const TaskId b = w.scheduler.schedule_once(1s, [&] { log.add("b"); }).id;
    const TaskId beat = w.scheduler.schedule_every(1s, 1s, [&] { log.add("beat"); }).id;
    const TaskId later = w.scheduler.schedule_once(5s, [&] { log.add("later"); }).id;
    w.clock.advance(1s);
    w.scheduler.shutdown(ShutdownPolicy::drain);
    LLD_CHECK_EQ(joined(log.lines()), std::string("a b beat"));
    LLD_CHECK_EQ(w.info(a).state, TaskState::succeeded);
    LLD_CHECK_EQ(w.info(b).state, TaskState::succeeded);
    // The periodic task ran its due run once more and was then not rescheduled.
    LLD_CHECK_EQ(w.info(beat).state, TaskState::cancelled);
    LLD_CHECK_EQ(w.info(beat).reason, CancelReason::shutdown);
    LLD_CHECK_EQ(w.info(beat).runs, 1);
    LLD_CHECK_EQ(w.info(later).state, TaskState::cancelled);
    LLD_CHECK_EQ(w.info(later).runs, 0);
}
// [/snippet:shutdown-tests]

LLD_TEST(ac_6_3_no_task_runs_after_shutdown_returns) {
    World w(3);
    std::latch started(1);
    std::atomic<bool> finished{false};
    std::atomic<int> runs{0};
    static_cast<void>(w.scheduler.schedule_once(0s, [&] {
        started.count_down();
        while (w.scheduler.accepting()) std::this_thread::yield();
        finished = true;
    }));
    for (int i = 0; i < 3; ++i)
        static_cast<void>(w.scheduler.schedule_every(1s, 1s, [&] { ++runs; }));
    started.wait();
    w.clock.advance(1s);  // not w.advance: the blocker keeps the scheduler busy until shutdown
    w.scheduler.shutdown(ShutdownPolicy::drain);
    LLD_CHECK(finished.load());  // the running task ended before shutdown returned
    const int runs_at_shutdown = runs.load();
    w.clock.advance(100s);       // the workers are gone: nothing can run
    LLD_CHECK_EQ(runs.load(), runs_at_shutdown);
}

LLD_TEST(ac_6_4_schedule_after_shutdown_is_refused_with_the_reason) {
    World w;
    w.scheduler.shutdown(ShutdownPolicy::drain);
    LLD_CHECK(!w.scheduler.accepting());
    const Scheduled once = w.scheduler.schedule_once(1s, [] {});
    LLD_CHECK_EQ(once.refusal, Refusal::shut_down);
    LLD_CHECK_EQ(once.id, TaskId{0});
    LLD_CHECK_EQ(w.scheduler.schedule_every(1s, 1s, [] {}).refusal, Refusal::shut_down);
}

LLD_TEST(ac_6_5_a_second_shutdown_returns_and_changes_nothing) {
    World w;
    const TaskId id = w.scheduler.schedule_once(5s, [] {}).id;
    w.scheduler.shutdown(ShutdownPolicy::discard);
    w.scheduler.shutdown(ShutdownPolicy::drain);
    LLD_CHECK_EQ(w.info(id).state, TaskState::cancelled);
    LLD_CHECK_EQ(w.scheduler.cancel(id), CancelResult::already_finished);
}

LLD_TEST(ac_6_6_shutdown_or_wait_until_idle_from_inside_a_task_is_refused) {
    World w;
    const TaskId stop = w.scheduler.schedule_once(1s, [&] {
        w.scheduler.shutdown(ShutdownPolicy::drain);
    }).id;
    const TaskId wait = w.scheduler.schedule_once(1s, [&] { w.scheduler.wait_until_idle(); }).id;
    w.advance(1s);
    LLD_CHECK_EQ(w.info(stop).state, TaskState::failed);
    LLD_CHECK_EQ(w.info(stop).error, std::string("shutdown called from a task"));
    LLD_CHECK_EQ(w.info(wait).error, std::string("wait_until_idle called from a task"));
    LLD_CHECK(w.scheduler.accepting());
}

LLD_TEST(ac_6_7_the_destructor_shuts_down_and_discards_pending_tasks) {
    auto token = std::make_shared<int>(0);
    std::atomic<int> runs{0};
    {
        World w(2);
        static_cast<void>(w.scheduler.schedule_once(1s, [token, &runs] { ++runs; }));
        static_cast<void>(w.scheduler.schedule_every(1s, 1s, [token, &runs] { ++runs; }));
    }
    LLD_CHECK_EQ(runs.load(), 0);
    LLD_CHECK_EQ(token.use_count(), 1L);  // the scheduler's copies are gone
}

// 7. The clock

// [snippet:wake-test]
LLD_TEST(ac_7_1_moving_the_clock_always_wakes_a_waiting_worker) {
    // A lost wake-up would leave a due task unrun, and wait_until_idle would then never
    // return (the test would hang and time out). Repeating it many times, with the clock moved
    // while workers are deciding to sleep, gives a lost wake-up many chances to happen.
    World w(2);
    std::atomic<int> runs{0};
    for (int i = 1; i <= 300; ++i) {
        static_cast<void>(w.scheduler.schedule_once(1s, [&] { ++runs; }));
        w.advance(1s);
        LLD_CHECK_EQ(runs.load(), i);
    }
}
// [/snippet:wake-test]

LLD_TEST(ac_7_2_the_manual_clock_never_goes_backwards) {
    ManualClock clock;
    clock.advance(3s);
    LLD_CHECK_THROWS(clock.advance(-1s), std::invalid_argument);
    LLD_CHECK_EQ(duration_cast<seconds>(clock.now().time_since_epoch()).count(), 3LL);
}

LLD_TEST(ac_7_3_the_system_clock_runs_a_task_that_is_due_now) {
    SystemClock clock;
    Scheduler scheduler(clock, 2);
    std::atomic<int> runs{0};
    const TaskId id = scheduler.schedule_once(0s, [&] { ++runs; }).id;
    scheduler.wait_until_idle();
    LLD_CHECK_EQ(runs.load(), 1);
    const TaskInfo info = scheduler.info(id).value();
    LLD_CHECK_EQ(info.state, TaskState::succeeded);
}

// 8. Real threads

LLD_TEST(ac_8_1_tasks_run_in_parallel_on_every_worker) {
    constexpr std::size_t workers = 4;
    World w(workers);
    // Each task waits until all four are running at once. With fewer than four workers
    // running tasks in parallel, they would wait forever.
    std::latch all_running(workers);
    for (std::size_t i = 0; i < workers; ++i)
        static_cast<void>(w.scheduler.schedule_once(0s, [&] { all_running.arrive_and_wait(); }));
    w.scheduler.wait_until_idle();
    LLD_CHECK(all_running.try_wait());
}

LLD_TEST(ac_8_2_many_threads_scheduling_at_once_get_unique_ids_and_each_task_runs_once) {
    World w(3);
    constexpr std::size_t threads = 4;
    constexpr std::size_t each = 100;
    std::vector<std::atomic<int>> runs(threads * each);
    std::vector<std::vector<TaskId>> ids(threads);
    std::latch go(threads);
    {
        std::vector<std::jthread> schedulers;
        for (std::size_t t = 0; t < threads; ++t) {
            schedulers.emplace_back([&, t] {
                go.arrive_and_wait();
                for (std::size_t i = 0; i < each; ++i) {
                    std::atomic<int>& counter = runs[t * each + i];
                    ids[t].push_back(w.scheduler.schedule_once(1s, [&counter] { ++counter; }).id);
                }
            });
        }
    }  // the jthreads join here
    w.advance(1s);
    std::set<TaskId> unique;
    for (const auto& list : ids) unique.insert(list.begin(), list.end());
    LLD_CHECK_EQ(unique.size(), threads * each);
    LLD_CHECK(unique.count(0) == 0);
    bool each_ran_once = true;
    for (const auto& counter : runs) each_ran_once = each_ran_once && counter.load() == 1;
    LLD_CHECK(each_ran_once);
}

// [snippet:race-test]
LLD_TEST(ac_8_3_a_cancel_racing_the_start_either_prevents_the_run_or_reports_it_running) {
    for (int round = 0; round < 20; ++round) {
        World w(4);
        constexpr std::size_t tasks = 100;
        std::vector<std::atomic<int>> runs(tasks);
        std::vector<TaskId> ids;
        for (std::size_t i = 0; i < tasks; ++i) {
            std::atomic<int>& counter = runs[i];
            ids.push_back(w.scheduler.schedule_once(1s, [&counter] { ++counter; }).id);
        }
        std::vector<CancelResult> answers(tasks, CancelResult::unknown_task);
        std::latch go(3);
        {
            // One thread makes every task due while two others cancel the even-numbered ones.
            std::jthread mover([&] {
                go.arrive_and_wait();
                w.clock.advance(1s);
            });
            std::jthread low([&] {
                go.arrive_and_wait();
                for (std::size_t i = 0; i < tasks / 2; i += 2) answers[i] = w.scheduler.cancel(ids[i]);
            });
            std::jthread high([&] {
                go.arrive_and_wait();
                for (std::size_t i = tasks / 2; i < tasks; i += 2)
                    answers[i] = w.scheduler.cancel(ids[i]);
            });
        }
        w.scheduler.wait_until_idle();
        bool consistent = true;
        for (std::size_t i = 0; i < tasks; ++i) {
            const TaskInfo info = w.info(ids[i]);
            const int ran = runs[i].load();
            if (i % 2 == 1 || answers[i] != CancelResult::cancelled) {
                // Not cancelled in time: it ran exactly once and succeeded.
                consistent = consistent && ran == 1 && info.state == TaskState::succeeded;
            } else {
                consistent = consistent && ran == 0 && info.state == TaskState::cancelled;
            }
        }
        LLD_CHECK(consistent);
    }
}
// [/snippet:race-test]

LLD_TEST(ac_8_4_cancel_from_another_thread_while_a_periodic_task_runs_stops_it) {
    World w(2);
    std::latch started(1);
    std::latch release(1);
    std::atomic<int> runs{0};
    const TaskId id = w.scheduler.schedule_every(1s, 1s, [&] {
        if (++runs == 1) {
            started.count_down();
            release.wait();
        }
    }).id;
    w.clock.advance(1s);
    started.wait();  // the first run is in progress on a worker
    LLD_CHECK_EQ(w.scheduler.cancel(id), CancelResult::running);
    LLD_CHECK_EQ(w.info(id).state, TaskState::running);
    release.count_down();
    w.scheduler.wait_until_idle();
    LLD_CHECK_EQ(w.info(id).state, TaskState::cancelled);
    w.advance(10s);
    LLD_CHECK_EQ(runs.load(), 1);
}

LLD_TEST(ac_8_5_concurrent_shutdowns_and_schedules_leave_no_task_pending) {
    for (int round = 0; round < 20; ++round) {
        World w(3);
        std::atomic<int> runs{0};
        std::vector<TaskId> accepted[2];
        Refusal refused[2] = {Refusal::none, Refusal::none};
        std::latch go(4);
        {
            std::vector<std::jthread> threads;
            for (std::size_t t = 0; t < 2; ++t) {
                threads.emplace_back([&, t] {
                    go.arrive_and_wait();
                    const Duration delay = t == 0 ? Duration::zero() : Duration{hours{1}};
                    for (;;) {
                        const Scheduled s = w.scheduler.schedule_once(delay, [&] { ++runs; });
                        if (!s.ok()) {
                            refused[t] = s.refusal;
                            break;
                        }
                        accepted[t].push_back(s.id);
                    }
                });
            }
            threads.emplace_back([&] {
                go.arrive_and_wait();
                w.scheduler.shutdown(ShutdownPolicy::drain);
            });
            threads.emplace_back([&] {
                go.arrive_and_wait();
                w.scheduler.shutdown(ShutdownPolicy::discard);
            });
        }
        LLD_CHECK_EQ(refused[0], Refusal::shut_down);
        LLD_CHECK_EQ(refused[1], Refusal::shut_down);
        int succeeded = 0;
        bool settled = true;
        for (const auto& list : accepted) {
            for (const TaskId id : list) {
                const TaskInfo info = w.info(id);
                if (info.state == TaskState::succeeded) ++succeeded;
                else settled = settled && info.state == TaskState::cancelled &&
                               info.reason == CancelReason::shutdown;
            }
        }
        LLD_CHECK(settled);
        LLD_CHECK_EQ(succeeded, runs.load());
    }
}

// 12. Wake-ups forced into their worst order
//
// Two races are too narrow for the tests above to hit reliably: a clock move between a
// worker's last look at the time and its sleep, and a cancel between a worker waking and it
// taking the task that woke it. HookClock forwards to a ManualClock and lets a test hold a
// worker at exactly those points, so each race happens on every run.

namespace {

// [snippet:hook-clock]
class HookClock final : public Clock {
public:
    [[nodiscard]] TimePoint now() const override {
        if (watched_ != std::thread::id{} && watched_ == std::this_thread::get_id() &&
            !seen_now_.exchange(true))
            on_now_->count_down();
        return inner_.now();
    }

    void wait_until(std::unique_lock<std::mutex>& lock, std::condition_variable& wake,
                    TimePoint deadline) const override {
        if (stall_.exchange(false)) {
            // Hold the scheduler's lock, as a worker does between reading the time and
            // sleeping, until the test says go or a bounded number of turns have passed (with
            // a correct scheduler, advance cannot finish while this holds the lock).
            stalled_->count_down();
            for (int turn = 0; turn < 100000 && !go_; ++turn) std::this_thread::yield();
        }
        inner_.wait_until(lock, wake, deadline);
        if (pause_.exchange(false)) {
            // Just woken: let go of the lock, and wait for the test, before looking at the queue.
            lock.unlock();
            paused_->count_down();
            resume_->wait();
            lock.lock();
        }
    }

    [[nodiscard]] std::uint64_t add_waker(Waker waker) override {
        return inner_.add_waker(std::move(waker));
    }
    void remove_waker(std::uint64_t id) noexcept override { inner_.remove_waker(id); }

    void advance(Duration step) { inner_.advance(step); }

    // The next wait_until holds the lock before sleeping, and counts down `stalled`.
    void stall_next_wait(std::latch& stalled) {
        stalled_ = &stalled;
        stall_ = true;
    }
    void go() { go_ = true; }

    // The next wait_until, once woken, releases the lock, counts down `paused`, and waits
    // for `resume`.
    void pause_after_next_wake(std::latch& paused, std::latch& resume) {
        paused_ = &paused;
        resume_ = &resume;
        pause_ = true;
    }

    // The first now() called on `thread` counts down `called`.
    void watch_now(std::thread::id thread, std::latch& called) {
        on_now_ = &called;
        watched_ = thread;
    }

private:
    ManualClock inner_;
    // The pointers are set before the flag that publishes them (atomic, so the worker that
    // sees the flag sees the pointer too).
    mutable std::atomic<bool> stall_{false};
    std::latch* stalled_ = nullptr;
    std::atomic<bool> go_{false};
    mutable std::atomic<bool> pause_{false};
    std::latch* paused_ = nullptr;
    std::latch* resume_ = nullptr;
    std::latch* on_now_ = nullptr;
    std::atomic<std::thread::id> watched_{};
    mutable std::atomic<bool> seen_now_{false};
};
// [/snippet:hook-clock]

}  // namespace

// [snippet:forced-race-tests]
LLD_TEST(ac_12_1_a_clock_move_just_before_a_worker_sleeps_still_wakes_it) {
    HookClock clock;
    Scheduler scheduler(clock, 1);
    std::latch stalled(1);
    clock.stall_next_wait(stalled);
    std::atomic<int> runs{0};
    (void)scheduler.schedule_once(1s, [&runs] { ++runs; });
    stalled.wait();     // the worker has seen "not due yet" and holds the lock
    clock.advance(1s);  // time_moved needs that lock, so it notifies only once the worker sleeps
    clock.go();
    scheduler.wait_until_idle();  // with the notify lost, this would never return
    LLD_CHECK_EQ(runs.load(), 1);
}

LLD_TEST(ac_12_2_cancelling_the_due_task_before_a_worker_takes_it_ends_wait_until_idle) {
    HookClock clock;
    Scheduler scheduler(clock, 1);
    // First make sure the worker is in wait_until: if the clock moved before that, the worker
    // would find the task due and run it without ever sleeping.
    std::latch stalled(1);
    clock.stall_next_wait(stalled);
    std::atomic<int> runs{0};
    const TaskId id = scheduler.schedule_once(1s, [&runs] { ++runs; }).id;
    stalled.wait();
    std::latch paused(1);
    std::latch resume(1);
    clock.pause_after_next_wake(paused, resume);
    clock.go();
    clock.advance(1s);
    paused.wait();  // the task is due, no task is running, and the worker is held off the lock
    std::latch checked(1);
    clock.watch_now(std::this_thread::get_id(), checked);
    CancelResult answer = CancelResult::unknown_task;
    std::jthread canceller([&] {
        // wait_until_idle reads the time while it checks, with the lock held, and then sleeps.
        // So this cancel gets the lock only once that wait is asleep, and must wake it.
        checked.wait();
        answer = scheduler.cancel(id);
        resume.count_down();
    });
    scheduler.wait_until_idle();
    canceller.join();
    LLD_CHECK_EQ(answer, CancelResult::cancelled);
    LLD_CHECK_EQ(runs.load(), 0);
    const TaskInfo info = scheduler.info(id).value();
    LLD_CHECK_EQ(info.state, TaskState::cancelled);
}
// [/snippet:forced-race-tests]
