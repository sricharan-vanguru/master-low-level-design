#include "jobs.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace print_release {

int HeldJobs::hold(UserId owner, std::string document, int pages, Minutes now) {
    if (pages < 1) throw std::invalid_argument("a print job needs at least one page");
    const int id = next_id_++;
    jobs_.push_back({id, std::move(owner), std::move(document), 1, pages, now});
    return id;
}

std::vector<PrintJob> HeldJobs::jobs_for(const UserId& owner) const {
    std::vector<PrintJob> result;
    for (const PrintJob& job : jobs_) {
        if (job.owner == owner) result.push_back(job);
    }
    return result;
}

bool HeldJobs::remove(int job_id) {
    return std::erase_if(jobs_, [job_id](const PrintJob& job) { return job.id == job_id; }) > 0;
}

// [snippet:keep-unprinted]
// After a jam or an offline printer: the first `pages_printed` pages of the
// job came out, so move the job's start forward past them and keep the rest
// held. Throws std::logic_error, changing nothing, for an unknown job or an
// impossible page count.
void HeldJobs::keep_unprinted(int job_id, int pages_printed) {
    // std::ranges::find with a third argument, &PrintJob::id (a "pointer to
    // member"), compares each job's id with job_id, rather than comparing
    // whole jobs. It returns an iterator: a position in jobs_, which `->`
    // reads and writes through, or jobs_.end() if there is no match.
    const auto job = std::ranges::find(jobs_, job_id, &PrintJob::id);
    if (job == jobs_.end()) throw std::logic_error("no held job with that ID");
    // Printing every page is not an interruption, and would leave a job with
    // no pages (breaking I-6). Checked before anything changes.
    if (pages_printed < 0 || pages_printed >= job->pages) {
        throw std::logic_error("impossible page count in a printer report");
    }
    // Both checks passed, so 0 <= pages_printed < pages, and after these two
    // lines the job has at least one page left. The `const` on `job` only
    // stops it from being moved to another position; it is not a
    // const_iterator, so the job it points to can still be changed.
    // Example: first_page 1, pages 10, 4 printed gives first_page 5, pages 6.
    job->first_page += pages_printed;
    job->pages -= pages_printed;
}
// [/snippet:keep-unprinted]

int HeldJobs::expire(Minutes now) {
    return static_cast<int>(std::erase_if(
        jobs_, [now](const PrintJob& job) { return now - job.submitted_at >= hold_limit; }));
}

}  // namespace print_release
