#include "release_station.hpp"

#include <utility>

namespace variant_a {

ReleaseStation::ReleaseStation(PrinterId printer, HeldJobs& held, Quotas& quotas,
                               PrintServer& server)
    : printer_(std::move(printer)), held_(held), quotas_(quotas), server_(server) {}

// [snippet:release]
// Answer A: release a user's held jobs, oldest first, charging each one to
// that user's own quota. Returns one result per held job; an empty vector
// if the user had nothing held.
std::vector<JobResult> ReleaseStation::release(const UserId& user) {
    // The user's own account: nothing outside this service is asked.
    // A reference, so try_charge below changes the stored account.
    QuotaAccount& quota = quotas_.account_for(user);
    std::vector<JobResult> results;
    // jobs_for returns a new vector (a temporary). A range-for keeps that
    // temporary alive until the loop ends, and because it is a copy,
    // held_.remove below cannot pull a job out from under the loop.
    for (const PrintJob& job : held_.jobs_for(user)) {
        // All of the job's pages or none: a job that does not fit is
        // reported, left held, and the loop moves on to the next job.
        if (!quota.try_charge(job.pages)) {
            results.push_back({job.id, JobOutcome::over_quota});
            continue;
        }
        // Charged: print it here, then stop holding it.
        server_.print(printer_, job);
        held_.remove(job.id);
        results.push_back({job.id, JobOutcome::printed});
    }
    return results;
}
// [/snippet:release]

}  // namespace variant_a
