#include "jobs.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace print_release {

int HeldJobs::hold(UserId owner, std::string document, int pages, Minutes now) {
    if (pages < 1) throw std::invalid_argument("a print job needs at least one page");
    const int id = next_id_++;
    jobs_.push_back({id, std::move(owner), std::move(document), pages, now});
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

// [snippet:expire]
// Deletes every job that has waited 24 hours or more, and says how many went.
// `now` is the current time on the same clock as submitted_at.
int HeldJobs::expire(Minutes now) {
    // A lambda (a small unnamed function) that answers "has this job
    // expired?". [now] copies `now` into it so it can use it. hold_limit
    // needs no capture: it is a static member of the class.
    // `now - job.submitted_at` is how long the job has waited. `>=` means a
    // job held for exactly 24 hours is deleted (AC-3.1: "24 hours or more").
    const auto expired = [now](const PrintJob& job) {
        return now - job.submitted_at >= hold_limit;
    };
    // std::erase_if (C++20) removes every element the lambda says yes to,
    // keeps the others in their old order, and returns how many it removed
    // (a std::size_t, hence the static_cast to int).
    return static_cast<int>(std::erase_if(jobs_, expired));
}
// [/snippet:expire]

}  // namespace print_release
