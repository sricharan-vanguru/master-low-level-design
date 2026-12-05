#pragma once

#include <vector>

#include "jobs.hpp"
#include "quota.hpp"

namespace variant_a {

// The print server, an outside system (C-1).
class PrintServer {
public:
    virtual ~PrintServer() = default;
    virtual void print(const PrinterId& printer, const PrintJob& job) = 0;
};

enum class JobOutcome { printed, over_quota };

struct JobResult {
    int job_id = 0;
    JobOutcome outcome = JobOutcome::printed;
};

// [snippet:station]
// One printer's release station. The badge lookup is as in the acceptance
// example; this variant starts from the user the badge belongs to.
// Holds non-owning references: the caller keeps all four alive.
class ReleaseStation {
public:
    ReleaseStation(PrinterId printer, HeldJobs& held, Quotas& quotas, PrintServer& server);

    [[nodiscard]] std::vector<JobResult> release(const UserId& user);

private:
    PrinterId printer_;
    HeldJobs& held_;
    Quotas& quotas_;
    PrintServer& server_;
};
// [/snippet:station]

}  // namespace variant_a
