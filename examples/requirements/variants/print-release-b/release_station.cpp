#include "release_station.hpp"

#include <optional>
#include <utility>

namespace variant_b {

ReleaseStation::ReleaseStation(PrinterId printer, HeldJobs& held, const TeamDirectory& teams,
                               TeamBudgets& budgets, PrintServer& server)
    : printer_(std::move(printer)), held_(held), teams_(teams), budgets_(budgets),
      server_(server) {}

// [snippet:release]
// Answer B: release a user's held jobs, oldest first, charging each one to
// their team's shared budget. Two lookups come first (team, then budget);
// if either finds nothing, nothing prints. Otherwise the loop is the same
// shape as answer A's, with the team budget in place of a personal quota.
ReleaseResult ReleaseStation::release(const UserId& user) {
    // New with answer B: ask another outside system before charging anything.
    const std::optional<TeamId> team = teams_.team_of(user);
    // `?:` reads "if there is a team, look up its budget, otherwise
    // nullptr". *team reads the TeamId out of the optional, which is only
    // done when `team` holds one. Either way, budget ends up null when
    // there is no team or the team has no budget.
    TeamBudget* budget = team ? budgets_.budget_for(*team) : nullptr;
    // Assumption B1 (to confirm): no team, or no budget, means nothing prints
    // and the jobs stay held.
    if (budget == nullptr) return {ReleaseOutcome::no_team_budget, {}};

    ReleaseResult result;
    // As in answer A: jobs_for returns a copy, kept alive for the whole
    // loop, so held_.remove below is safe.
    for (const PrintJob& job : held_.jobs_for(user)) {
        // The balance is shared: what this user prints, teammates cannot.
        // budget-> calls through the pointer, which is known not to be null.
        if (!budget->try_charge(user, job.pages)) {
            result.jobs.push_back({job.id, JobOutcome::over_team_budget});
            continue;
        }
        server_.print(printer_, job);
        held_.remove(job.id);
        result.jobs.push_back({job.id, JobOutcome::printed});
    }
    return result;
}
// [/snippet:release]

}  // namespace variant_b
