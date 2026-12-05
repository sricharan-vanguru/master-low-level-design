#include "release_station.hpp"

#include <utility>

namespace print_release {

ReleaseStation::ReleaseStation(PrinterId printer, const BadgeDirectory& badges, HeldJobs& held,
                               Quotas& quotas, PrintServer& server)
    : printer_(std::move(printer)), badges_(badges), held_(held), quotas_(quotas), server_(server) {}

// [snippet:release]
// Use case UC-2: someone has badged in at this station's printer. Find out
// who they are, then go through their held jobs, oldest first, printing
// each one that fits their quota. Returns what happened to every job; never
// throws for an unknown badge or an empty queue.
ReleaseResult ReleaseStation::release(const BadgeId& badge) {
    // Ask the badge system who this is. An empty optional means "unknown
    // badge", and `!user` is true for an empty optional.
    const std::optional<UserId> user = badges_.owner_of(badge);
    // Early return: build a ReleaseResult from braces, outcome first and an
    // empty list of jobs (`{}`) second. Nothing has been printed or changed.
    if (!user) return {ReleaseOutcome::badge_not_recognised, {}};

    // FR-8: only this user's jobs. FR-3: oldest first.
    // *user reads the UserId out of the optional; it is safe because the
    // check above has ruled out an empty one. `jobs` is a copy, so removing
    // printed jobs from held_ below cannot disturb this loop.
    const std::vector<PrintJob> jobs = held_.jobs_for(*user);
    if (jobs.empty()) return {ReleaseOutcome::no_jobs_waiting, {}};

    // A reference to the user's account inside quotas_, so try_charge
    // below changes the real account, not a copy.
    QuotaAccount& quota = quotas_.account_for(*user);
    ReleaseResult result;  // outcome starts as released, with no jobs yet
    for (const PrintJob& job : jobs) {
        // [snippet:assumption-a5]
        // FR-4: each job is judged on its own. A job that does not fit is
        // not printed and stays held (assumption A5, Q20).
        // try_charge either takes all of the job's pages and returns true,
        // or takes none and returns false; it never charges part of a job.
        if (!quota.try_charge(pages_charged(job))) {
            result.jobs.push_back({job.id, JobOutcome::over_quota});
            // `continue` skips the rest of this pass and goes on to the next
            // job, so a later, smaller job can still print.
            continue;
        }
        // [/snippet:assumption-a5]
        // Here the pages are already charged: print, then stop holding it.
        // remove's true/false answer is not needed: the job came from
        // held_ moments ago, so it is there.
        server_.print(printer_, job);
        held_.remove(job.id);
        result.jobs.push_back({job.id, JobOutcome::printed});
    }
    return result;
}
// [/snippet:release]

std::string panel_text(const ReleaseResult& result) {
    switch (result.outcome) {
        case ReleaseOutcome::badge_not_recognised:
            return "Badge not recognised.";
        case ReleaseOutcome::no_jobs_waiting:
            return "No jobs waiting.";
        case ReleaseOutcome::released:
            break;
    }
    int printed = 0;
    int refused = 0;
    for (const JobResult& job : result.jobs) {
        if (job.outcome == JobOutcome::printed) {
            ++printed;
        } else {
            ++refused;
        }
    }
    std::string text = "Printing " + std::to_string(printed) + " job(s).";
    if (refused > 0) {
        text += " " + std::to_string(refused) + " job(s) not printed: quota exceeded.";
    }
    return text;
}

}  // namespace print_release
