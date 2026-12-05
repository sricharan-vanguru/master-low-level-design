#include "jobs.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace variant_b {

int HeldJobs::hold(UserId owner, std::string document, int pages) {
    if (pages < 1) throw std::invalid_argument("a print job needs at least one page");
    const int id = next_id_++;
    jobs_.push_back({id, std::move(owner), std::move(document), pages});
    return id;
}

std::vector<PrintJob> HeldJobs::jobs_for(const UserId& owner) const {
    std::vector<PrintJob> mine;
    for (const PrintJob& job : jobs_) {
        if (job.owner == owner) mine.push_back(job);
    }
    return mine;
}

void HeldJobs::remove(int job_id) {
    std::erase_if(jobs_, [job_id](const PrintJob& job) { return job.id == job_id; });
}

}  // namespace variant_b
