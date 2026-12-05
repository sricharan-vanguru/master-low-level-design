// CS-11 step 1 demo: run-once and periodic tasks on a manual clock, a task that throws, a
// cancel, and a shutdown. The demo moves the clock by hand and waits until the scheduler is
// idle after each move, so nothing sleeps and the output is the same on every run. It uses one
// worker so that tasks due at the same moment print in a fixed order; the tests use several.

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>

#include "clock.hpp"
#include "scheduler.hpp"

using namespace sched;
using namespace std::chrono;

namespace {

long long seconds_of(TimePoint time) {
    return duration_cast<seconds>(time.time_since_epoch()).count();
}

void show(const Scheduler& scheduler, TaskId id, const std::string& name) {
    const TaskInfo info = scheduler.info(id).value();
    std::cout << "  " << name << " (task " << id << "): " << to_string(info.state)
              << ", runs " << info.runs;
    if (info.state == TaskState::cancelled) std::cout << ", reason " << to_string(info.reason);
    if (!info.error.empty()) std::cout << ", error \"" << info.error << "\"";
    std::cout << "\n";
}

}  // namespace

// [snippet:demo]
int main() {
    ManualClock clock;
    Scheduler scheduler(clock, 1);

    // Each task prints when it runs. The worker prints while the main thread is blocked in
    // wait_until_idle, so the two never print at the same time.
    auto say = [&clock](const std::string& what) {
        std::cout << "  t=" << seconds_of(clock.now()) << "s " << what << "\n";
    };
    // Moves the clock forward, then waits until every task now due has run.
    auto advance_to = [&](seconds when) {
        // Print first: once the clock moves, the worker may print at once.
        std::cout << "clock at " << when.count() << "s\n";
        clock.advance(when - duration_cast<seconds>(clock.now().time_since_epoch()));
        scheduler.wait_until_idle();
    };

    const TaskId report = scheduler.schedule_once(5s, [&] { say("report: sent"); }).id;
    const TaskId beat = scheduler.schedule_every(10s, 10s, [&] { say("heartbeat"); }).id;
    const TaskId flaky =
        scheduler.schedule_once(7s, [&] { throw std::runtime_error("disk full"); }).id;
    const TaskId cleanup = scheduler.schedule_once(30s, [&] { say("cleanup"); }).id;
    std::cout << "scheduled report, heartbeat (every 10s from 10s), flaky, cleanup\n";
    std::cout << "cancel cleanup: " << to_string(scheduler.cancel(cleanup)) << "\n";

    advance_to(5s);
    advance_to(7s);
    show(scheduler, flaky, "flaky");
    // The single worker survived the throw, so later tasks still run.
    advance_to(10s);
    // A jump past two planned runs (20s and 30s): the heartbeat runs once, late, and the
    // missed runs are skipped. The next one is planned for 40s, not 45s.
    advance_to(35s);
    advance_to(39s);
    advance_to(40s);

    const TaskId late = scheduler.schedule_once(20s, [&] { say("late"); }).id;
    std::cout << "shutdown (drain)\n";
    scheduler.shutdown(ShutdownPolicy::drain);
    const Scheduled refused = scheduler.schedule_once(0s, [&] { say("too late"); });
    std::cout << "schedule after shutdown: "
              << (refused.ok() ? std::string("accepted")
                               : "refused, " + std::string(to_string(refused.refusal)))
              << "\n";

    std::cout << "final states:\n";
    show(scheduler, report, "report");
    show(scheduler, beat, "heartbeat");
    show(scheduler, flaky, "flaky");
    show(scheduler, cleanup, "cleanup");
    show(scheduler, late, "late");
}
// [/snippet:demo]
