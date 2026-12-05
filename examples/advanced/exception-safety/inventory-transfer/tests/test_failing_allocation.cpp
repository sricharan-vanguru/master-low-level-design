#include "failing_allocation.hpp"
#include "recording_audit.hpp"
#include "warehouse.hpp"

#include <lld_test.hpp>

#include <new>
#include <vector>

using inv::Line;
using inv::Warehouse;

namespace {

using Send = void (Warehouse::*)(Warehouse&, const std::vector<Line>&, inv::AuditSink&);

struct Outcome {
    int failure_points = 0;   // allocations that were made to fail
    int unchanged = 0;        // ...after which both warehouses were as before
    bool totals_kept = true;  // every failure kept the total stock
};

// [snippet:every-failure]
// Runs the transfer once for each allocation it makes, making that one
// allocation fail, until a run makes no allocation fail and so succeeds.
// `send` is a pointer to one of Warehouse's three send functions (the
// Send type above), so the same loop tests each version. The result
// counts the failure points, how many of them left everything unchanged,
// and whether every failure kept the total stock.
Outcome fail_each_allocation(Send send) {
    Outcome outcome;
    // `for (int n = 0;; ++n)` has no condition: it repeats until the
    // `return` below. Run n lets the first n allocations succeed and makes
    // allocation number n + 1 fail.
    for (int n = 0;; ++n) {
        // A fresh setup on every run, made before the failure is armed, so
        // these allocations are never the ones that fail.
        Warehouse north("North");
        Warehouse south("South");
        north.receive("bolt", 10);
        north.receive("nut", 4);
        south.receive("bolt", 1);
        const Warehouse north_before = north;
        const Warehouse south_before = south;
        const std::vector<Line> lines{{"bolt", 3}, {"nut", 2}};   // nut is new to south
        RecordingAudit audit;

        bool failed = false;
        fault::fail_after(n);  // arm: n allocations succeed, then one fails
        try {
            // Calls the member function that `send` points at, on north.
            // `.*` joins an object and a pointer to a member function; the
            // brackets are needed because a call binds more tightly.
            (north.*send)(south, lines, audit);
        } catch (const std::bad_alloc&) {
            failed = true;
        }
        // armed() turns false once the failure has been thrown, so
        // `reached` says whether allocation number n + 1 happened at all.
        const bool reached = !fault::armed();
        fault::stop();  // disarm, so the checks below can allocate safely
        // If the call succeeded, LLD_CHECK(!reached) makes sure that is
        // because it made no more than n allocations, not because it caught
        // the failure itself. Then runs 0 to n - 1 have failed each of its
        // allocations once, and the loop ends.
        if (!failed) {
            LLD_CHECK(!reached);   // it succeeded, so no failure was reached and swallowed
            LLD_CHECK_EQ(south.count("nut"), 2);
            return outcome;
        }
        // The call threw: compare both warehouses and the audit with how
        // they were before. Equal is what the strong guarantee promises.
        ++outcome.failure_points;
        if (north == north_before && south == south_before && audit.entries.empty()) {
            ++outcome.unchanged;
        }
        // 15 = 10 bolts + 4 nuts in North + 1 bolt in South. Keeping it is
        // the least the basic guarantee must do.
        if (north.total() + south.total() != 15) outcome.totals_kept = false;
    }
}
// [/snippet:every-failure]

}  // namespace

// [snippet:fault-tests]
// For each version, run the loop above. `failure_points > 0` proves the
// loop really made some allocation fail; without it, a version that
// allocated nothing would pass without testing anything. Strong: every
// failure point left everything unchanged. &Warehouse::send is a pointer
// to the member function, passed as the Send argument.
LLD_TEST(send_keeps_the_strong_guarantee_whichever_allocation_fails) {
    const Outcome outcome = fail_each_allocation(&Warehouse::send);
    LLD_CHECK(outcome.failure_points > 0);
    LLD_CHECK_EQ(outcome.unchanged, outcome.failure_points);
}

LLD_TEST(send_by_copy_keeps_the_strong_guarantee_whichever_allocation_fails) {
    const Outcome outcome = fail_each_allocation(&Warehouse::send_by_copy);
    LLD_CHECK(outcome.failure_points > 0);
    LLD_CHECK_EQ(outcome.unchanged, outcome.failure_points);
}

// Basic but not strong: every failure kept the total, and at least one
// failure left a change behind.
LLD_TEST(line_by_line_keeps_only_the_basic_guarantee) {
    const Outcome outcome = fail_each_allocation(&Warehouse::send_line_by_line);
    LLD_CHECK(outcome.totals_kept);                          // basic: still valid
    LLD_CHECK(outcome.unchanged < outcome.failure_points);   // not strong
}
// [/snippet:fault-tests]
