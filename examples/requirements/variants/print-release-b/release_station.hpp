#pragma once

#include <vector>

#include "budget.hpp"
#include "jobs.hpp"

namespace variant_b {

// The print server, an outside system (C-1).
class PrintServer {
public:
    virtual ~PrintServer() = default;
    virtual void print(const PrinterId& printer, const PrintJob& job) = 0;
};

// New with answer B: a release can fail before any job is looked at.
enum class ReleaseOutcome { released, no_team_budget };

enum class JobOutcome { printed, over_team_budget };

struct JobResult {
    int job_id = 0;
    JobOutcome outcome = JobOutcome::printed;
};

struct ReleaseResult {
    ReleaseOutcome outcome = ReleaseOutcome::released;
    std::vector<JobResult> jobs;
};

// [snippet:station]
// One printer's release station. The badge lookup is as in the acceptance
// example; this variant starts from the user the badge belongs to.
// Holds non-owning references: the caller keeps all five alive.
class ReleaseStation {
public:
    ReleaseStation(PrinterId printer, HeldJobs& held, const TeamDirectory& teams,
                   TeamBudgets& budgets, PrintServer& server);

    [[nodiscard]] ReleaseResult release(const UserId& user);

private:
    PrinterId printer_;
    HeldJobs& held_;
    const TeamDirectory& teams_;
    TeamBudgets& budgets_;
    PrintServer& server_;
};
// [/snippet:station]

}  // namespace variant_b
