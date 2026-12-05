#pragma once

#include <string>
#include <vector>

namespace variant_b {

using UserId = std::string;
using PrinterId = std::string;

struct PrintJob {
    int id = 0;
    UserId owner;
    std::string document;
    int pages = 0;
};

// Held jobs in submission order. Owns the jobs by value. Expiry (FR-7) is
// left out: the answer to Q7 does not change it.
class HeldJobs {
public:
    // Returns the new job's ID. Throws std::invalid_argument if pages < 1.
    int hold(UserId owner, std::string document, int pages);

    // The owner's held jobs, oldest first.
    [[nodiscard]] std::vector<PrintJob> jobs_for(const UserId& owner) const;

    void remove(int job_id);

    [[nodiscard]] int count() const { return static_cast<int>(jobs_.size()); }

private:
    std::vector<PrintJob> jobs_;
    int next_id_ = 1;
};

}  // namespace variant_b
