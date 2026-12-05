#include "release_station.hpp"

#include <utility>

namespace print_release {

ReleaseStation::ReleaseStation(PrinterId printer, const BadgeDirectory& badges, HeldJobs& held,
                               Quotas& quotas, PrintServer& server)
    : printer_(std::move(printer)), badges_(badges), held_(held), quotas_(quotas), server_(server) {}

// [snippet:release]
// UC-2 with failures handled. Same shape as the acceptance example: find
// the user, get their held jobs oldest first, charge and print each one.
// What is new: the badge lookup can fail, and once the printer has a
// problem, no later job is charged or sent.
ReleaseResult ReleaseStation::release(const BadgeId& badge) {
    // Declared before the try block so it is still in scope after it. It
    // starts empty and is filled in only if the lookup answers.
    std::optional<UserId> user;
    try {
        user = badges_.owner_of(badge);
        // Only this one exception type is caught. Any other exception, from
        // a bug for example, is not hidden: it passes straight out of release.
    } catch (const BadgeSystemUnavailable&) {
        // F-1 (Q17): no badge system, no releases. Nothing has changed yet.
        return {ReleaseOutcome::badge_system_unavailable, {}};
    }
    // The lookup answered: an empty optional means an unknown badge.
    if (!user) return {ReleaseOutcome::badge_not_recognised, {}};

    // A copy of the user's jobs, oldest first. print_one changes or removes
    // the stored jobs in held_, but never this copy, so the loop is safe.
    const std::vector<PrintJob> jobs = held_.jobs_for(*user);
    if (jobs.empty()) return {ReleaseOutcome::no_jobs_waiting, {}};

    QuotaAccount& quota = quotas_.account_for(*user);  // the real account
    ReleaseResult result;
    // Starts true; turns false after the first job that was charged but did
    // not print completely (interrupted or not sent), and then stays false
    // for the rest of this release. An over-quota job does not change it.
    bool printer_ok = true;
    for (const PrintJob& job : jobs) {
        // After a printer problem, later jobs are not charged or sent; they
        // stay held for another printer.
        if (!printer_ok) {
            result.jobs.push_back({job.id, JobOutcome::not_attempted, 0});
            continue;
        }
        // Charge first, all or nothing. A job over quota is not a printer
        // problem, so printer_ok stays true and the next job is still tried.
        if (!quota.try_charge(pages_charged(job))) {
            result.jobs.push_back({job.id, JobOutcome::over_quota, 0});
            continue;
        }
        // Charged; print_one sends it and corrects the charge if not every
        // page came out. Any outcome but printed (interrupted or not_sent)
        // sets printer_ok to false.
        const JobResult printed = print_one(job, quota);
        printer_ok = printed.outcome == JobOutcome::printed;
        result.jobs.push_back(printed);
    }
    return result;
}
// [/snippet:release]

// [snippet:print-one]
// Called by release only after the whole job has been charged. Sends the
// job, then makes the charge and the held job match what came out, so
// that the user pays for exactly the pages printed (I-3). Three endings:
// not sent, completed, or interrupted part-way.
JobResult ReleaseStation::print_one(const PrintJob& job, QuotaAccount& quota) {
    // Declared outside the try block so it can be read after it.
    PrintReport report;
    try {
        report = server_.print(printer_, job);
    } catch (const PrintServerUnavailable&) {
        // F-4: no page was sent. Undo the charge; the job was never removed.
        // The refund cannot throw: these pages were charged a moment ago.
        quota.refund(pages_charged(job));
        return {job.id, JobOutcome::not_sent, 0};
    }
    // Every page came out: the charge was right, so only the held job
    // needs to go.
    if (report.status == PrintStatus::completed) {
        held_.remove(job.id);
        return {job.id, JobOutcome::printed, job.pages};
    }
    // F-2, F-3 (FR-9): jammed or offline part-way. The printed pages stay
    // charged (I-3); the rest stay held, from the next page (I-2), and are
    // refunded until they print. keep_unprinted checks the report first, so
    // an impossible report (F-7) throws before the refund.
    // The order matters: if keep_unprinted throws, the exception leaves
    // print_one and release at once, the job is unchanged, and the full
    // charge stays. Example: 10 pages charged, jam after 4 gives
    // keep_unprinted(id, 4), then a refund of 10 - 4 = 6, so 4 stay charged.
    held_.keep_unprinted(job.id, report.pages_printed);
    quota.refund(job.pages - report.pages_printed);
    return {job.id, JobOutcome::interrupted, report.pages_printed};
}
// [/snippet:print-one]

std::string panel_text(const ReleaseResult& result) {
    switch (result.outcome) {
        case ReleaseOutcome::badge_not_recognised:
            return "Badge not recognised.";
        case ReleaseOutcome::badge_system_unavailable:
            return "Badge system unavailable. Try again later.";
        case ReleaseOutcome::no_jobs_waiting:
            return "No jobs waiting.";
        case ReleaseOutcome::released:
            break;
    }
    int printed = 0;
    int refused = 0;
    int held = 0;
    for (const JobResult& job : result.jobs) {
        switch (job.outcome) {
            case JobOutcome::printed:
                ++printed;
                break;
            case JobOutcome::over_quota:
                ++refused;
                break;
            case JobOutcome::interrupted:
            case JobOutcome::not_sent:
            case JobOutcome::not_attempted:
                ++held;
                break;
        }
    }
    std::string text;
    auto add = [&text](const std::string& part) { text += (text.empty() ? "" : " ") + part; };
    if (printed > 0) add(std::to_string(printed) + " job(s) printed.");
    if (refused > 0) add(std::to_string(refused) + " job(s) not printed: quota exceeded.");
    if (held > 0) add("Printer problem: " + std::to_string(held) + " job(s) still held; try another printer.");
    return text;
}

}  // namespace print_release
