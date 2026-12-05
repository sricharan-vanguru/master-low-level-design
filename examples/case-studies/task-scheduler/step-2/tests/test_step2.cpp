// Step 2 tests. Groups 1 to 8 are the step 1 tests, unchanged: retries and dependencies are
// off by default, so step 1 behaviour still holds. Group 9 covers retries, group 10
// dependencies, group 11 dependencies under real concurrency, and group 12 two races forced
// into their worst order by a test clock. Tests are named after the acceptance criteria on
// the CS-11 page (ac_<group>_<number>). Every test starts real worker threads, and groups 8,
// 11 and 12 add threads of their own, so the CMake label `concurrency` makes the tsan preset
// run this file. No test sleeps: each one moves a ManualClock and then
// waits on the scheduler or on a std::latch.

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
Task blocker(Scheduler& scheduler, std::latch& started) {
    return [&scheduler, &started] {
        started.count_down();
        while (scheduler.accepting()) std::this_thread::yield();
    };
}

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

// Step 2 helpers.
namespace {

TaskSpec make_spec(Task task, Duration delay = Duration::zero()) {
    TaskSpec spec;
    spec.task = std::move(task);
    spec.delay = delay;
    return spec;
}

// A task that writes its name and the time it ran, such as "A@5".
Task timed(World& w, Log& log, std::string name) {
    return [&w, &log, name] { log.add(name + "@" + std::to_string(w.now())); };
}

// A task that writes its name.
Task named(Log& log, std::string name) {
    return [&log, name] { log.add(name); };
}

RetryPolicy retries(int max_retries, Duration first_backoff, Duration max_backoff) {
    RetryPolicy policy;
    policy.max_retries = max_retries;
    policy.first_backoff = first_backoff;
    policy.max_backoff = max_backoff;
    return policy;
}

// A task that throws on its first `failures` runs, writing "F@t" (failed) or "ok@t".
Task fails_first(World& w, Log& log, int failures) {
    auto count = std::make_shared<int>(0);  // only the worker running the task touches it
    return [&w, &log, failures, count] {
        if (++*count <= failures) {
            log.add("F@" + std::to_string(w.now()));
            throw std::runtime_error("failure " + std::to_string(*count));
        }
        log.add("ok@" + std::to_string(w.now()));
    };
}

}  // namespace

// 9. Retries

// [snippet:retry-tests]
LLD_TEST(ac_9_1_retries_wait_a_doubling_backoff_measured_from_each_failure) {
    World w;
    Log log;
    TaskSpec spec = make_spec(fails_first(w, log, 3), 1s);
    spec.retry = retries(3, 1s, 60s);
    const TaskId id = w.scheduler.schedule(std::move(spec)).id;
    // Failures at 1, 2 and 4; retries 1, 2 and 4 seconds after them.
    for (int step = 0; step < 8; ++step) w.advance(1s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("F@1 F@2 F@4 ok@8"));
    const TaskInfo info = w.info(id);
    LLD_CHECK_EQ(info.state, TaskState::succeeded);
    LLD_CHECK_EQ(info.runs, 4);
    LLD_CHECK_EQ(info.failures, 3);
    LLD_CHECK_EQ(info.error, std::string("failure 3"));  // the latest failure is kept
}

LLD_TEST(ac_9_2_the_failure_after_the_last_retry_is_final_and_recorded) {
    World w;
    Log log;
    TaskSpec spec = make_spec(fails_first(w, log, 100), 1s);
    spec.retry = retries(2, 1s, 60s);
    const TaskId id = w.scheduler.schedule(std::move(spec)).id;
    for (int step = 0; step < 4; ++step) w.advance(1s);
    w.advance(100s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("F@1 F@2 F@4"));
    const TaskInfo info = w.info(id);
    LLD_CHECK_EQ(info.state, TaskState::failed);
    LLD_CHECK_EQ(info.runs, 3);
    LLD_CHECK_EQ(info.failures, 3);
    LLD_CHECK_EQ(info.error, std::string("failure 3"));
}

LLD_TEST(ac_9_3_the_backoff_never_exceeds_max_backoff) {
    World w;
    Log log;
    TaskSpec spec = make_spec(fails_first(w, log, 100), 1s);
    spec.retry = retries(4, 2s, 5s);  // waits 2, 4, then 5, 5 (8 and 16 capped)
    const TaskId id = w.scheduler.schedule(std::move(spec)).id;
    for (int step = 0; step < 20; ++step) w.advance(1s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("F@1 F@3 F@7 F@12 F@17"));
    LLD_CHECK_EQ(w.info(id).state, TaskState::failed);
}
// [/snippet:retry-tests]

LLD_TEST(ac_9_4_a_bad_retry_policy_is_refused_and_uses_no_id) {
    World w;
    const auto try_policy = [&w](RetryPolicy policy) {
        TaskSpec spec = make_spec([] {});
        spec.retry = policy;
        return w.scheduler.schedule(std::move(spec)).refusal;
    };
    LLD_CHECK_EQ(try_policy(retries(-1, 1s, 1s)), Refusal::bad_retry);
    LLD_CHECK_EQ(try_policy(retries(1, 0s, 1s)), Refusal::bad_retry);
    LLD_CHECK_EQ(try_policy(retries(1, -1s, 1s)), Refusal::bad_retry);
    LLD_CHECK_EQ(try_policy(retries(1, 2s, 1s)), Refusal::bad_retry);
    // With no retries the backoff is never used, so it is not checked.
    LLD_CHECK_EQ(try_policy(retries(0, 0s, 0s)), Refusal::none);
    LLD_CHECK_EQ(w.scheduler.schedule_once(1s, [] {}).id, TaskId{2});
}

LLD_TEST(ac_9_5_cancelling_a_task_waiting_for_its_retry_stops_it) {
    World w;
    Log log;
    TaskSpec spec = make_spec(fails_first(w, log, 1), 1s);
    spec.retry = retries(1, 5s, 5s);
    const TaskId id = w.scheduler.schedule(std::move(spec)).id;
    w.advance(1s);
    LLD_CHECK_EQ(w.info(id).state, TaskState::pending);  // the retry is queued for 6s
    LLD_CHECK_EQ(w.scheduler.cancel(id), CancelResult::cancelled);
    w.advance(10s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("F@1"));
    const TaskInfo info = w.info(id);
    LLD_CHECK_EQ(info.state, TaskState::cancelled);
    LLD_CHECK_EQ(info.reason, CancelReason::by_request);
    LLD_CHECK_EQ(info.error, std::string("failure 1"));
}

LLD_TEST(ac_9_6_a_run_that_fails_after_cancel_was_called_is_not_retried) {
    World w;
    std::latch started(1);
    std::latch release(1);
    TaskSpec spec = make_spec([&] {
        started.count_down();
        release.wait();
        throw std::runtime_error("late failure");
    }, 1s);
    spec.retry = retries(3, 1s, 1s);
    const TaskId id = w.scheduler.schedule(std::move(spec)).id;
    w.clock.advance(1s);
    started.wait();
    LLD_CHECK_EQ(w.scheduler.cancel(id), CancelResult::running);
    release.count_down();
    w.scheduler.wait_until_idle();
    w.advance(10s);
    const TaskInfo info = w.info(id);
    LLD_CHECK_EQ(info.state, TaskState::failed);
    LLD_CHECK_EQ(info.runs, 1);
}

LLD_TEST(ac_9_7_a_periodic_task_retries_then_keeps_its_planned_times) {
    World w;
    Log log;
    // Every 10s from 10s. The runs at 10 and 30 fail; each gets one retry, 3s later. The retry
    // at 13 succeeds, and the next run is at 20, not 23. A success resets the retry count, so
    // the failure at 30 gets its retry too; that one fails, which is final.
    auto count = std::make_shared<int>(0);
    TaskSpec spec = make_spec([&w, &log, count] {
        ++*count;
        const bool fail = *count == 1 || *count >= 4;
        log.add((fail ? "F@" : "ok@") + std::to_string(w.now()));
        if (fail) throw std::runtime_error("tick failed");
    }, 10s);
    spec.period = 10s;
    spec.retry = retries(1, 3s, 3s);
    const TaskId id = w.scheduler.schedule(std::move(spec)).id;
    for (const int step : {10, 3, 7, 10, 3, 20}) w.advance(seconds{step});
    LLD_CHECK_EQ(joined(log.lines()), std::string("F@10 ok@13 ok@20 F@30 F@33"));
    const TaskInfo info = w.info(id);
    LLD_CHECK_EQ(info.state, TaskState::failed);
    LLD_CHECK_EQ(info.runs, 5);
    LLD_CHECK_EQ(info.failures, 3);
}

LLD_TEST(ac_9_8_a_run_that_fails_during_a_drain_is_not_retried) {
    World w;
    std::latch started(1);
    (void)w.scheduler.schedule_once(1s, blocker(w.scheduler, started));
    TaskSpec spec = make_spec([] { throw std::runtime_error("no"); }, 1s);
    spec.retry = retries(3, 1s, 1s);
    const TaskId id = w.scheduler.schedule(std::move(spec)).id;
    w.clock.advance(1s);
    started.wait();  // the only worker is busy; the failing task is due behind it
    w.scheduler.shutdown(ShutdownPolicy::drain);
    const TaskInfo info = w.info(id);
    LLD_CHECK_EQ(info.state, TaskState::failed);
    LLD_CHECK_EQ(info.runs, 1);
}

LLD_TEST(ac_9_9_a_retry_not_yet_due_at_shutdown_is_cancelled) {
    World w;
    Log log;
    TaskSpec spec = make_spec(fails_first(w, log, 1), 1s);
    spec.retry = retries(1, 5s, 5s);
    const TaskId id = w.scheduler.schedule(std::move(spec)).id;
    w.advance(1s);
    w.scheduler.shutdown(ShutdownPolicy::drain);
    const TaskInfo info = w.info(id);
    LLD_CHECK_EQ(info.state, TaskState::cancelled);
    LLD_CHECK_EQ(info.reason, CancelReason::shutdown);
    LLD_CHECK_EQ(info.runs, 1);
}

// 10. Dependencies

LLD_TEST(ac_10_1_a_task_waits_for_its_dependency_and_its_delay_counts_from_then) {
    World w;
    Log log;
    const TaskId a = w.scheduler.schedule_once(5s, timed(w, log, "A")).id;
    TaskSpec spec = make_spec(timed(w, log, "B"), 3s);
    spec.after = {a};
    const TaskId b = w.scheduler.schedule(std::move(spec)).id;
    LLD_CHECK_EQ(w.info(b).state, TaskState::waiting);
    w.advance(5s);
    LLD_CHECK_EQ(w.info(b).state, TaskState::pending);
    w.advance(2s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("A@5"));
    w.advance(1s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("A@5 B@8"));
}

LLD_TEST(ac_10_2_a_dependency_that_already_succeeded_is_met_at_once) {
    World w;
    Log log;
    const TaskId a = w.scheduler.schedule_once(1s, timed(w, log, "A")).id;
    w.advance(1s);
    TaskSpec spec = make_spec(timed(w, log, "B"), 2s);
    spec.after = {a};
    const TaskId b = w.scheduler.schedule(std::move(spec)).id;
    LLD_CHECK_EQ(w.info(b).state, TaskState::pending);
    w.advance(2s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("A@1 B@3"));
}

LLD_TEST(ac_10_3_a_task_with_several_dependencies_waits_for_all_of_them) {
    World w;
    Log log;
    const TaskId a = w.scheduler.schedule_once(1s, timed(w, log, "A")).id;
    const TaskId b = w.scheduler.schedule_once(3s, timed(w, log, "B")).id;
    TaskSpec spec = make_spec(timed(w, log, "C"));
    spec.after = {b, a, a};  // order and repeats do not matter
    const TaskId c = w.scheduler.schedule(std::move(spec)).id;
    w.advance(1s);
    LLD_CHECK_EQ(w.info(c).state, TaskState::waiting);
    w.advance(2s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("A@1 B@3 C@3"));
}

// [snippet:dependency-tests]
LLD_TEST(ac_10_4_a_final_failure_cancels_every_task_behind_it_with_reason_and_cause) {
    World w;
    Log log;
    std::vector<TaskSpec> specs;
    specs.push_back(make_spec([] { throw std::runtime_error("bad input"); }, 1s));
    for (std::size_t i = 1; i < 4; ++i) {
        specs.push_back(make_spec(named(log, "dependent")));
        specs.back().after_spec = {i - 1};
    }
    const Batch batch = w.scheduler.schedule_all(std::move(specs));
    LLD_CHECK(batch.ok());
    w.advance(1s);
    w.advance(10s);
    LLD_CHECK(log.lines().empty());
    const TaskInfo first = w.info(batch.ids[1]);
    LLD_CHECK_EQ(first.state, TaskState::cancelled);
    LLD_CHECK_EQ(first.reason, CancelReason::dependency_failed);
    LLD_CHECK_EQ(first.cause, batch.ids[0]);
    for (std::size_t i = 2; i < 4; ++i) {
        const TaskInfo info = w.info(batch.ids[i]);
        LLD_CHECK_EQ(info.state, TaskState::cancelled);
        LLD_CHECK_EQ(info.reason, CancelReason::dependency_cancelled);
        LLD_CHECK_EQ(info.cause, batch.ids[i - 1]);
        LLD_CHECK_EQ(info.runs, 0);
    }
}

LLD_TEST(ac_10_5_cancelling_a_dependency_cancels_its_dependents) {
    World w;
    Log log;
    const TaskId a = w.scheduler.schedule_once(1s, named(log, "A")).id;
    TaskSpec spec = make_spec(named(log, "B"));
    spec.after = {a};
    const TaskId b = w.scheduler.schedule(std::move(spec)).id;
    LLD_CHECK_EQ(w.scheduler.cancel(a), CancelResult::cancelled);
    w.advance(5s);
    LLD_CHECK(log.lines().empty());
    const TaskInfo info = w.info(b);
    LLD_CHECK_EQ(info.state, TaskState::cancelled);
    LLD_CHECK_EQ(info.reason, CancelReason::dependency_cancelled);
    LLD_CHECK_EQ(info.cause, a);
}
// [/snippet:dependency-tests]

LLD_TEST(ac_10_6_a_waiting_task_can_be_cancelled_and_its_dependency_still_runs) {
    World w;
    Log log;
    const TaskId a = w.scheduler.schedule_once(1s, named(log, "A")).id;
    TaskSpec spec_b = make_spec(named(log, "B"));
    spec_b.after = {a};
    const TaskId b = w.scheduler.schedule(std::move(spec_b)).id;
    TaskSpec spec_c = make_spec(named(log, "C"));
    spec_c.after = {b};
    const TaskId c = w.scheduler.schedule(std::move(spec_c)).id;
    LLD_CHECK_EQ(w.scheduler.cancel(b), CancelResult::cancelled);
    LLD_CHECK_EQ(w.scheduler.cancel(b), CancelResult::already_finished);
    w.advance(1s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("A"));
    const TaskInfo info_b = w.info(b);
    LLD_CHECK_EQ(info_b.reason, CancelReason::by_request);
    const TaskInfo info_c = w.info(c);
    LLD_CHECK_EQ(info_c.reason, CancelReason::dependency_cancelled);
    LLD_CHECK_EQ(info_c.cause, b);
}

LLD_TEST(ac_10_7_a_dependency_that_succeeds_on_a_retry_releases_its_dependents) {
    World w;
    Log log;
    TaskSpec spec_a = make_spec(fails_first(w, log, 1), 1s);
    spec_a.retry = retries(1, 1s, 1s);
    const TaskId a = w.scheduler.schedule(std::move(spec_a)).id;
    TaskSpec spec_b = make_spec(timed(w, log, "B"));
    spec_b.after = {a};
    const TaskId b = w.scheduler.schedule(std::move(spec_b)).id;
    w.advance(1s);
    LLD_CHECK_EQ(w.info(b).state, TaskState::waiting);  // a failure with a retry left is not final
    w.advance(1s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("F@1 ok@2 B@2"));
}

LLD_TEST(ac_10_8_unknown_dependencies_are_refused_and_use_no_id) {
    World w;
    TaskSpec spec = make_spec([] {});
    spec.after = {99};
    LLD_CHECK_EQ(w.scheduler.schedule(std::move(spec)).refusal, Refusal::unknown_dependency);
    std::vector<TaskSpec> specs;
    specs.push_back(make_spec([] {}));
    specs.push_back(make_spec([] {}));
    specs[1].after_spec = {2};  // only positions 0 and 1 exist
    const Batch batch = w.scheduler.schedule_all(std::move(specs));
    LLD_CHECK_EQ(batch.refusal, Refusal::unknown_dependency);
    LLD_CHECK_EQ(batch.spec, std::size_t{1});
    LLD_CHECK(batch.ids.empty());
    LLD_CHECK(!w.scheduler.info(1).has_value());
    LLD_CHECK_EQ(w.scheduler.schedule_once(1s, [] {}).id, TaskId{1});
}

// [snippet:cycle-test]
LLD_TEST(ac_10_9_a_batch_with_a_cycle_is_refused_whole) {
    World w;
    std::atomic<int> runs{0};
    const auto batch_of = [&runs](std::vector<std::vector<std::size_t>> links) {
        std::vector<TaskSpec> specs;
        for (auto& link : links) {
            specs.push_back(make_spec([&runs] { ++runs; }));
            specs.back().after_spec = std::move(link);
        }
        return specs;
    };
    const Batch self = w.scheduler.schedule_all(batch_of({{0}}));
    LLD_CHECK_EQ(self.refusal, Refusal::dependency_cycle);
    const Batch pair = w.scheduler.schedule_all(batch_of({{}, {2}, {1}}));
    LLD_CHECK_EQ(pair.refusal, Refusal::dependency_cycle);
    LLD_CHECK_EQ(pair.spec, std::size_t{1});
    // 1 -> 3 -> 2 -> 1, and 4 waits behind the cycle; 0 is fine on its own.
    const Batch ring = w.scheduler.schedule_all(batch_of({{}, {3}, {1}, {2}, {1}}));
    LLD_CHECK_EQ(ring.refusal, Refusal::dependency_cycle);
    LLD_CHECK_EQ(ring.spec, std::size_t{1});
    LLD_CHECK(ring.ids.empty());
    w.advance(5s);
    LLD_CHECK_EQ(runs.load(), 0);
    LLD_CHECK(!w.scheduler.info(1).has_value());
    LLD_CHECK_EQ(w.scheduler.schedule_once(1s, [] {}).id, TaskId{1});
}
// [/snippet:cycle-test]

LLD_TEST(ac_10_10_a_periodic_task_cannot_be_a_dependency) {
    World w;
    const TaskId beat = w.scheduler.schedule_every(1s, 1s, [] {}).id;
    TaskSpec spec = make_spec([] {});
    spec.after = {beat};
    LLD_CHECK_EQ(w.scheduler.schedule(std::move(spec)).refusal, Refusal::periodic_dependency);
    std::vector<TaskSpec> specs;
    specs.push_back(make_spec([] {}));
    specs.push_back(make_spec([] {}, 1s));
    specs[1].period = 1s;
    specs[0].after_spec = {1};
    const Batch batch = w.scheduler.schedule_all(std::move(specs));
    LLD_CHECK_EQ(batch.refusal, Refusal::periodic_dependency);
    LLD_CHECK_EQ(batch.spec, std::size_t{0});
}

LLD_TEST(ac_10_11_a_dependency_that_already_failed_or_was_cancelled_is_refused) {
    World w;
    const TaskId failed = w.scheduler.schedule_once(1s, [] { throw std::runtime_error("x"); }).id;
    const TaskId cancelled = w.scheduler.schedule_once(1s, [] {}).id;
    LLD_CHECK_EQ(w.scheduler.cancel(cancelled), CancelResult::cancelled);
    w.advance(1s);
    for (const TaskId dependency : {failed, cancelled}) {
        TaskSpec spec = make_spec([] {});
        spec.after = {dependency};
        LLD_CHECK_EQ(w.scheduler.schedule(std::move(spec)).refusal, Refusal::dependency_finished);
    }
}

LLD_TEST(ac_10_12_a_batch_may_list_a_task_before_its_dependency_and_form_a_diamond) {
    World w;
    Log log;
    // 0 D waits for 2 and 3; 1 A; 2 B and 3 C wait for A.
    std::vector<TaskSpec> specs;
    specs.push_back(make_spec(named(log, "D")));
    specs.push_back(make_spec(named(log, "A"), 1s));
    specs.push_back(make_spec(named(log, "B")));
    specs.push_back(make_spec(named(log, "C")));
    specs[0].after_spec = {2, 3};
    specs[2].after_spec = {1};
    specs[3].after_spec = {1};
    const Batch batch = w.scheduler.schedule_all(std::move(specs));
    LLD_CHECK(batch.ok());
    LLD_CHECK_EQ(batch.ids.size(), std::size_t{4});
    LLD_CHECK_EQ(batch.ids[0], TaskId{1});
    LLD_CHECK_EQ(batch.ids[3], TaskId{4});
    w.advance(1s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("A B C D"));
    LLD_CHECK_EQ(w.info(batch.ids[0]).runs, 1);
}

LLD_TEST(ac_10_13_shutdown_cancels_waiting_tasks_even_if_a_dependency_is_drained) {
    World w;
    Log log;
    std::latch started(1);
    (void)w.scheduler.schedule_once(1s, blocker(w.scheduler, started));
    const TaskId a = w.scheduler.schedule_once(1s, named(log, "A")).id;
    TaskSpec spec = make_spec(named(log, "B"));
    spec.after = {a};
    const TaskId b = w.scheduler.schedule(std::move(spec)).id;
    w.clock.advance(1s);
    started.wait();  // A is due behind the blocker; B waits for A
    w.scheduler.shutdown(ShutdownPolicy::drain);
    LLD_CHECK_EQ(joined(log.lines()), std::string("A"));
    const TaskInfo info = w.info(b);
    LLD_CHECK_EQ(info.state, TaskState::cancelled);
    LLD_CHECK_EQ(info.reason, CancelReason::shutdown);
    LLD_CHECK_EQ(info.runs, 0);
}

LLD_TEST(ac_10_14_a_periodic_task_can_wait_for_a_dependency) {
    World w;
    Log log;
    const TaskId a = w.scheduler.schedule_once(5s, timed(w, log, "A")).id;
    TaskSpec spec = make_spec(timed(w, log, "P"), 2s);
    spec.period = 10s;
    spec.after = {a};
    (void)w.scheduler.schedule(std::move(spec));
    for (const int step : {5, 2, 10, 10}) w.advance(seconds{step});
    LLD_CHECK_EQ(joined(log.lines()), std::string("A@5 P@7 P@17 P@27"));
}

LLD_TEST(ac_10_15_dependents_released_together_run_in_the_order_they_were_scheduled) {
    World w;
    Log log;
    const TaskId a = w.scheduler.schedule_once(1s, named(log, "A")).id;
    for (const char* name : {"B", "C", "D"}) {
        TaskSpec spec = make_spec(named(log, name));
        spec.after = {a};
        (void)w.scheduler.schedule(std::move(spec));
    }
    w.advance(1s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("A B C D"));
}

LLD_TEST(ac_10_16_a_dependency_cancelled_during_a_successful_run_still_releases) {
    World w;
    Log log;
    std::latch started(1);
    std::latch release(1);
    const TaskId a = w.scheduler.schedule_once(1s, [&] {
        started.count_down();
        release.wait();
    }).id;
    TaskSpec spec = make_spec(named(log, "B"));
    spec.after = {a};
    const TaskId b = w.scheduler.schedule(std::move(spec)).id;
    w.clock.advance(1s);
    started.wait();
    LLD_CHECK_EQ(w.scheduler.cancel(a), CancelResult::running);
    release.count_down();
    w.scheduler.wait_until_idle();
    LLD_CHECK_EQ(w.info(a).state, TaskState::succeeded);  // the run's result stands
    LLD_CHECK_EQ(w.info(b).state, TaskState::succeeded);
}

LLD_TEST(ac_10_17_a_refused_batch_leaves_no_trace) {
    World w;
    Log log;
    const TaskId a = w.scheduler.schedule_once(1s, named(log, "A")).id;
    std::vector<TaskSpec> specs;
    specs.push_back(make_spec(named(log, "X")));
    specs.push_back(make_spec(named(log, "Y")));
    specs[0].after = {a};
    specs[1].after = {a, 99};  // unknown: the whole batch is refused
    const Batch batch = w.scheduler.schedule_all(std::move(specs));
    LLD_CHECK_EQ(batch.refusal, Refusal::unknown_dependency);
    LLD_CHECK_EQ(batch.spec, std::size_t{1});
    w.advance(1s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("A"));
    LLD_CHECK(!w.scheduler.info(a + 1).has_value());
    LLD_CHECK_EQ(w.scheduler.schedule_once(1s, [] {}).id, a + 1);
}

LLD_TEST(ac_10_18_a_task_cancelled_by_one_dependency_stays_cancelled_when_another_succeeds) {
    World w;
    Log log;
    const TaskId good = w.scheduler.schedule_once(2s, named(log, "good")).id;
    const TaskId bad = w.scheduler.schedule_once(1s, [] { throw std::runtime_error("x"); }).id;
    TaskSpec spec = make_spec(named(log, "C"));
    spec.after = {good, bad};
    const TaskId c = w.scheduler.schedule(std::move(spec)).id;
    w.advance(1s);
    w.advance(1s);
    LLD_CHECK_EQ(joined(log.lines()), std::string("good"));
    const TaskInfo info = w.info(c);
    LLD_CHECK_EQ(info.state, TaskState::cancelled);
    LLD_CHECK_EQ(info.reason, CancelReason::dependency_failed);
    LLD_CHECK_EQ(info.cause, bad);
}

LLD_TEST(ac_10_19_schedule_once_and_schedule_check_the_same_rules) {
    World w;
    LLD_CHECK_EQ(w.scheduler.schedule(make_spec(Task{})).refusal, Refusal::empty_task);
    LLD_CHECK_EQ(w.scheduler.schedule(make_spec([] {}, -1s)).refusal, Refusal::negative_delay);
    TaskSpec spec = make_spec([] {});
    spec.period = -1s;
    LLD_CHECK_EQ(w.scheduler.schedule(std::move(spec)).refusal, Refusal::bad_period);
    w.scheduler.shutdown(ShutdownPolicy::discard);
    LLD_CHECK_EQ(w.scheduler.schedule(make_spec([] {})).refusal, Refusal::shut_down);
}

// 11. Dependencies under concurrency

LLD_TEST(ac_11_1_dependencies_finishing_at_the_same_moment_release_the_dependent_once) {
    constexpr std::size_t deps = 4;
    for (int round = 0; round < 20; ++round) {
        World w(deps);
        std::latch together(deps);
        std::atomic<int> finished{0};
        std::atomic<int> runs{0};
        std::atomic<int> seen{-1};
        TaskSpec dependent = make_spec([&] {
            ++runs;
            seen = finished.load();
        });
        for (std::size_t i = 0; i < deps; ++i) {
            // Each dependency waits for the others, on its own worker, so all four finish at
            // about the same moment.
            dependent.after.push_back(w.scheduler.schedule_once(1s, [&] {
                together.arrive_and_wait();
                ++finished;
            }).id);
        }
        const TaskId id = w.scheduler.schedule(std::move(dependent)).id;
        w.advance(1s);
        LLD_CHECK_EQ(runs.load(), 1);
        LLD_CHECK_EQ(seen.load(), static_cast<int>(deps));
        LLD_CHECK_EQ(w.info(id).state, TaskState::succeeded);
    }
}

LLD_TEST(ac_11_2_one_failure_among_concurrent_dependencies_cancels_the_dependent) {
    constexpr std::size_t deps = 4;
    for (int round = 0; round < 20; ++round) {
        World w(deps);
        std::latch together(deps);
        std::atomic<int> runs{0};
        TaskSpec dependent = make_spec([&] { ++runs; });
        for (std::size_t i = 0; i < deps; ++i) {
            dependent.after.push_back(w.scheduler.schedule_once(1s, [&together, i] {
                together.arrive_and_wait();
                if (i == 0) throw std::runtime_error("one failed");
            }).id);
        }
        const TaskId failing = dependent.after[0];
        const TaskId id = w.scheduler.schedule(std::move(dependent)).id;
        w.advance(1s);
        LLD_CHECK_EQ(runs.load(), 0);
        const TaskInfo info = w.info(id);
        LLD_CHECK_EQ(info.state, TaskState::cancelled);
        LLD_CHECK_EQ(info.reason, CancelReason::dependency_failed);
        LLD_CHECK_EQ(info.cause, failing);
    }
}

LLD_TEST(ac_11_3_a_cancel_racing_a_dependency_chain_gives_a_consistent_result) {
    for (int round = 0; round < 20; ++round) {
        World w(4);
        constexpr std::size_t pairs = 50;
        std::vector<std::atomic<int>> runs(2 * pairs);
        std::vector<TaskId> ids;
        for (std::size_t p = 0; p < pairs; ++p) {
            std::vector<TaskSpec> specs;
            specs.push_back(make_spec([&counter = runs[2 * p]] { ++counter; }, 1s));
            specs.push_back(make_spec([&counter = runs[2 * p + 1]] { ++counter; }));
            specs[1].after_spec = {0};
            const Batch batch = w.scheduler.schedule_all(std::move(specs));
            ids.insert(ids.end(), batch.ids.begin(), batch.ids.end());
        }
        // Cancel the dependency of even pairs and the dependent of odd pairs while the clock
        // makes every dependency due.
        std::vector<CancelResult> answers(pairs, CancelResult::unknown_task);
        std::latch go(2);
        {
            std::jthread mover([&] {
                go.arrive_and_wait();
                w.clock.advance(1s);
            });
            std::jthread canceller([&] {
                go.arrive_and_wait();
                for (std::size_t p = 0; p < pairs; ++p)
                    answers[p] = w.scheduler.cancel(ids[2 * p + p % 2]);
            });
        }
        w.scheduler.wait_until_idle();
        bool consistent = true;
        for (std::size_t p = 0; p < pairs; ++p) {
            const TaskInfo dep = w.info(ids[2 * p]);
            const TaskInfo user = w.info(ids[2 * p + 1]);
            const int dep_runs = runs[2 * p].load();
            const int user_runs = runs[2 * p + 1].load();
            const bool stopped = answers[p] == CancelResult::cancelled;
            if (p % 2 == 0 && stopped) {
                consistent = consistent && dep_runs == 0 && user_runs == 0 &&
                             user.reason == CancelReason::dependency_cancelled &&
                             user.cause == ids[2 * p];
            } else if (p % 2 == 1 && stopped) {
                consistent = consistent && dep_runs == 1 && user_runs == 0 &&
                             dep.state == TaskState::succeeded &&
                             user.reason == CancelReason::by_request;
            } else {
                consistent = consistent && dep_runs == 1 && user_runs == 1 &&
                             dep.state == TaskState::succeeded &&
                             user.state == TaskState::succeeded;
            }
        }
        LLD_CHECK(consistent);
    }
}

LLD_TEST(ac_11_4_dependents_scheduled_while_their_dependency_completes_each_run_once) {
    for (int round = 0; round < 20; ++round) {
        World w(2);
        const TaskId a = w.scheduler.schedule_once(1s, [] {}).id;
        constexpr std::size_t threads = 4;
        constexpr std::size_t each = 50;
        std::vector<std::atomic<int>> runs(threads * each);
        std::vector<Refusal> refusals(threads * each, Refusal::shut_down);
        std::latch go(threads + 1);
        {
            std::vector<std::jthread> pool;
            for (std::size_t t = 0; t < threads; ++t) {
                pool.emplace_back([&, t] {
                    go.arrive_and_wait();
                    for (std::size_t i = 0; i < each; ++i) {
                        std::atomic<int>& counter = runs[t * each + i];
                        TaskSpec spec = make_spec([&counter] { ++counter; });
                        spec.after = {a};
                        refusals[t * each + i] = w.scheduler.schedule(std::move(spec)).refusal;
                    }
                });
            }
            pool.emplace_back([&] {
                go.arrive_and_wait();
                w.clock.advance(1s);
            });
        }
        w.scheduler.wait_until_idle();
        bool each_once = true;
        for (std::size_t i = 0; i < threads * each; ++i)
            each_once = each_once && refusals[i] == Refusal::none && runs[i].load() == 1;
        LLD_CHECK(each_once);
    }
}

// [snippet:chain-test]
LLD_TEST(ac_11_5_a_failure_at_the_head_of_a_long_chain_cancels_it_all_without_recursion) {
    World w(2);
    constexpr std::size_t length = 10000;
    std::atomic<int> runs{0};
    std::vector<TaskSpec> specs;
    specs.push_back(make_spec([] { throw std::runtime_error("head failed"); }, 1s));
    for (std::size_t i = 1; i < length; ++i) {
        specs.push_back(make_spec([&runs] { ++runs; }));
        specs.back().after_spec = {i - 1};
    }
    const Batch batch = w.scheduler.schedule_all(std::move(specs));
    LLD_CHECK(batch.ok());
    w.advance(1s);
    LLD_CHECK_EQ(runs.load(), 0);
    const TaskInfo tail = w.info(batch.ids.back());
    LLD_CHECK_EQ(tail.state, TaskState::cancelled);
    LLD_CHECK_EQ(tail.reason, CancelReason::dependency_cancelled);
    LLD_CHECK_EQ(tail.cause, batch.ids[length - 2]);
}
// [/snippet:chain-test]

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
