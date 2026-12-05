#pragma once

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "jobs.hpp"
#include "quota.hpp"

namespace print_release {

// [snippet:boundary]
// Thrown by a BadgeDirectory when the badge system does not answer in time.
// Its own exception type, so the station can catch exactly this failure and
// let any other exception pass. `using std::runtime_error::runtime_error;`
// borrows the base class's constructors, so it can be built from a message:
// BadgeSystemUnavailable("badge lookup timed out").
class BadgeSystemUnavailable : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// The badge system, seen from inside. Three possible answers: a user ID, an
// empty std::optional for a badge it does not know, or an exception when it
// cannot be asked at all. The first two are normal; the third is a failure.
class BadgeDirectory {
public:
    virtual ~BadgeDirectory() = default;
    // Throws BadgeSystemUnavailable if the badge system cannot be reached.
    [[nodiscard]] virtual std::optional<UserId> owner_of(const BadgeId& badge) const = 0;
};

// How a print job ended at the printer.
enum class PrintStatus { completed, jammed, offline };

// What the printer reports when a job ends: how it ended, and how many of
// the pages sent actually came out (counted from job.first_page).
struct PrintReport {
    PrintStatus status = PrintStatus::completed;
    int pages_printed = 0;
};

// Thrown by a PrintServer when the job never reached the printer. That is a
// different failure from a jam: no paper moved, so nothing was printed.
class PrintServerUnavailable : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// The print server, seen from inside. A job that reaches the printer
// always ends with a PrintReport, even when it fails part-way; a job that
// cannot be sent at all ends with an exception instead.
class PrintServer {
public:
    virtual ~PrintServer() = default;
    // Prints pages job.first_page onwards and waits for the printer's report.
    // Contract: if the status is jammed or offline, pages_printed is less
    // than job.pages (assumption A2: the printer can count them). Throws
    // PrintServerUnavailable only if no page was sent to the printer.
    virtual PrintReport print(const PrinterId& printer, const PrintJob& job) = 0;
};
// [/snippet:boundary]

// [snippet:station]
// What happened to the badge-in as a whole. badge_system_unavailable is new
// in this version: the badge system could not be asked.
enum class ReleaseOutcome { released, badge_not_recognised, badge_system_unavailable, no_jobs_waiting };

// What happened to one job. Every outcome except printed leaves the job (or
// what is left of it) held, so the user can try again.
enum class JobOutcome {
    printed,
    over_quota,
    interrupted,    // jammed or offline part-way; the rest is still held
    not_sent,       // the print server could not be reached; still held
    not_attempted,  // an earlier job hit a printer problem; still held
};

// One job's outcome. pages_printed is how many pages came out this time:
// the job's pages if printed, the printer's count if interrupted, else 0.
struct JobResult {
    int job_id = 0;
    JobOutcome outcome = JobOutcome::printed;
    int pages_printed = 0;
};

struct ReleaseResult {
    ReleaseOutcome outcome = ReleaseOutcome::released;
    std::vector<JobResult> jobs;  // one per held job, oldest first
};

std::string panel_text(const ReleaseResult& result);

// Releases jobs at one printer. Owns nothing: the directory, held jobs,
// quotas, and print server must outlive the station.
class ReleaseStation {
public:
    ReleaseStation(PrinterId printer, const BadgeDirectory& badges, HeldJobs& held,
                   Quotas& quotas, PrintServer& server);

    // Use case UC-2 with its failures handled: an unavailable badge system
    // or print server, and a jam or an offline printer part-way through.
    // Reports each of those in the result. Throws std::logic_error only if
    // the print server breaks its contract (an impossible report, F-7).
    ReleaseResult release(const BadgeId& badge);

private:
    // Prints one job that has already been charged. Sends it, then settles
    // the charge and the held job to match what really came out. Private:
    // it is a step of release, not something a caller should do alone.
    JobResult print_one(const PrintJob& job, QuotaAccount& quota);

    PrinterId printer_;
    const BadgeDirectory& badges_;
    HeldJobs& held_;
    Quotas& quotas_;
    PrintServer& server_;
};
// [/snippet:station]

}  // namespace print_release
