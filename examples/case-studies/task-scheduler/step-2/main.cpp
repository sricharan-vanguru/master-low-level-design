// CS-11 step 2 demo: a small pipeline (fetch, then transform, then publish) where fetch fails
// twice and succeeds on its second retry; a check that fails for good, which cancels the audit
// waiting for it; and two batches the scheduler refuses. As in step 1, the demo moves a manual
// clock by hand and waits until the scheduler is idle after each move, so nothing sleeps and
// the output is the same on every run. One worker keeps tasks due together in a fixed order.

#include <chrono>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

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
    std::cout << "  " << name << " (task " << id << "): " << to_string(info.state) << ", runs "
              << info.runs << ", failures " << info.failures;
    if (info.state == TaskState::cancelled) std::cout << ", reason " << to_string(info.reason);
    if (info.cause != 0) std::cout << " (task " << info.cause << ")";
    if (!info.error.empty()) std::cout << ", last error \"" << info.error << "\"";
    std::cout << "\n";
}

TaskSpec spec_of(Task task, Duration delay) {
    TaskSpec spec;
    spec.task = std::move(task);
    spec.delay = delay;
    return spec;
}

}  // namespace

// [snippet:demo]
int main() {
    ManualClock clock;
    Scheduler scheduler(clock, 1);

    auto say = [&clock](const std::string& what) {
        std::cout << "  t=" << seconds_of(clock.now()) << "s " << what << "\n";
    };
    auto advance_to = [&](seconds when) {
        // Print first: once the clock moves, the worker may print at once.
        std::cout << "clock at " << when.count() << "s\n";
        clock.advance(when - duration_cast<seconds>(clock.now().time_since_epoch()));
        scheduler.wait_until_idle();
    };

    // The pipeline, as one batch: transform waits for fetch (position 0), publish for
    // transform (position 1), and publish waits 5s more once transform is done.
    auto attempts = std::make_shared<int>(0);  // only the worker running fetch touches it
    std::vector<TaskSpec> pipeline;
    pipeline.push_back(spec_of([&say, attempts] {
        if (++*attempts <= 2) {
            say("fetch: failed, network down");
            throw std::runtime_error("network down");
        }
        say("fetch: done");
    }, 1s));
    pipeline[0].retry.max_retries = 3;  // retries 2s, 4s, 8s after a failure
    pipeline[0].retry.first_backoff = 2s;
    pipeline.push_back(spec_of([&] { say("transform: done"); }, 0s));
    pipeline[1].after_spec = {0};
    pipeline.push_back(spec_of([&] { say("publish: done"); }, 5s));
    pipeline[2].after_spec = {1};
    const Batch batch = scheduler.schedule_all(std::move(pipeline));
    const TaskId fetch = batch.ids[0];
    const TaskId transform = batch.ids[1];
    const TaskId publish = batch.ids[2];

    // A check with no retries, and an audit that waits for it.
    const TaskId check = scheduler.schedule_once(2s, [&] {
        say("check: failed, bad checksum");
        throw std::runtime_error("bad checksum");
    }).id;
    TaskSpec audit_spec = spec_of([&] { say("audit: done"); }, 0s);
    audit_spec.after = {check};
    const TaskId audit = scheduler.schedule(std::move(audit_spec)).id;
    std::cout << "scheduled fetch, transform, publish (one batch), check, audit\n";

    // Two batches that are refused whole: a cycle, and an unknown dependency.
    std::vector<TaskSpec> circle;
    circle.push_back(spec_of([] {}, 0s));
    circle.push_back(spec_of([] {}, 0s));
    circle[0].after_spec = {1};
    circle[1].after_spec = {0};
    const Batch cycle = scheduler.schedule_all(std::move(circle));
    std::cout << "batch with a cycle: refused, " << to_string(cycle.refusal) << " at spec "
              << cycle.spec << "\n";
    TaskSpec orphan = spec_of([] {}, 0s);
    orphan.after = {42};
    std::cout << "task after task 42: refused, "
              << to_string(scheduler.schedule(std::move(orphan)).refusal) << "\n";
    show(scheduler, transform, "transform");

    advance_to(1s);  // fetch fails; retry at 3s
    advance_to(2s);  // check fails for good; audit is cancelled
    advance_to(3s);  // fetch fails again; retry at 7s
    show(scheduler, fetch, "fetch");
    advance_to(7s);  // fetch succeeds, transform runs at once, publish is due at 12s
    advance_to(12s);

    std::cout << "shutdown (drain)\n";
    scheduler.shutdown(ShutdownPolicy::drain);
    std::cout << "final states:\n";
    show(scheduler, fetch, "fetch");
    show(scheduler, transform, "transform");
    show(scheduler, publish, "publish");
    show(scheduler, check, "check");
    show(scheduler, audit, "audit");
}
// [/snippet:demo]
