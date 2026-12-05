#pragma once

#include <optional>
#include <string>
#include <vector>

#include "jobs.hpp"
#include "quota.hpp"

namespace print_release {

// [snippet:boundary]
// The outside systems from the context diagram, seen from inside the
// boundary. Production code would implement these with the real badge
// system and print server; tests use small fakes.
//
// Each class is an interface: it says what can be asked, not how. `virtual`
// lets a derived class supply the real behaviour, and `= 0` means this class
// gives none, so you cannot create a plain BadgeDirectory, only a class
// derived from it. The virtual destructor makes it safe to destroy a derived
// object through a pointer to the interface.

// Asks the badge system who a badge belongs to. Returns the user's ID, or an
// empty std::optional (std::nullopt) if the badge is unknown: an unknown
// badge is an expected answer, not an error, so nothing is thrown.
class BadgeDirectory {
public:
    virtual ~BadgeDirectory() = default;
    [[nodiscard]] virtual std::optional<UserId> owner_of(const BadgeId& badge) const = 0;
};

// Sends one job to one printer. The station calls this only for jobs that
// have already been charged to the owner's quota.
class PrintServer {
public:
    virtual ~PrintServer() = default;
    virtual void print(const PrinterId& printer, const PrintJob& job) = 0;
};
// [/snippet:boundary]

// [snippet:station]
// What happened when a badge was used: the jobs were looked at, the badge
// was unknown, or the user had nothing waiting.
enum class ReleaseOutcome { released, badge_not_recognised, no_jobs_waiting };
// What happened to one job: printed, or left held because it did not fit.
enum class JobOutcome { printed, over_quota };

// One job's outcome, named by its ID.
struct JobResult {
    int job_id = 0;
    JobOutcome outcome = JobOutcome::printed;
};

// Everything one badge-in produced. `jobs` is empty unless outcome is
// released; then it has one entry per job the user had waiting.
struct ReleaseResult {
    ReleaseOutcome outcome = ReleaseOutcome::released;
    std::vector<JobResult> jobs;  // one per held job, oldest first
};

// The text the printer's panel shows for one result (FR-4: say why).
std::string panel_text(const ReleaseResult& result);

// Releases jobs at one printer. Owns nothing: the directory, held jobs,
// quotas, and print server must outlive the station.
// It holds references (&) to them, not copies, so every station in the
// building shares the same held jobs and the same quotas. A reference must
// be set when the object is built; it can never be made to refer to another
// object, and it can never be null.
class ReleaseStation {
public:
    ReleaseStation(PrinterId printer, const BadgeDirectory& badges, HeldJobs& held,
                   Quotas& quotas, PrintServer& server);

    // Use case UC-2: the user at this printer has just badged in. Prints
    // each of their held jobs that fits their quota and reports every job.
    // An unknown badge or no waiting jobs is reported in the result, not
    // thrown.
    ReleaseResult release(const BadgeId& badge);

private:
    PrinterId printer_;             // this station's own printer, a copy
    const BadgeDirectory& badges_;  // const: the station only asks, never changes it
    HeldJobs& held_;
    Quotas& quotas_;
    PrintServer& server_;
};
// [/snippet:station]

}  // namespace print_release
