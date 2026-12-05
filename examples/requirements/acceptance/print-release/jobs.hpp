#pragma once

#include <chrono>
#include <string>
#include <vector>

namespace print_release {

using UserId = std::string;
using BadgeId = std::string;
using PrinterId = std::string;
// Time since the service started counting; only differences matter here.
using Minutes = std::chrono::minutes;

// [snippet:jobs]
// One document waiting at the print server: plain data with no rules of its
// own, so a struct with public fields is enough. UserId is just a
// std::string (see the `using` lines above), and Minutes is a
// std::chrono::minutes, a count of minutes that cannot be mixed up with a
// plain int by accident. The `= 0` and `{0}` give every field a starting
// value, so a PrintJob is never full of garbage.
struct PrintJob {
    int id = 0;               // given by HeldJobs::hold, starting from 1
    UserId owner;             // the user who sent the job
    std::string document;     // the file name, shown in the printer log
    int pages = 0;            // what the job costs from the owner's quota
    Minutes submitted_at{0};  // when the print server reported it
};

// Jobs reported by the print server, held until their owner releases them
// (FR-1) or until they expire (FR-7). Owns the jobs by value: they live in
// the vector below, so nothing needs to be freed by hand. Callers get copies
// of jobs (from jobs_for), never pointers into the vector.
class HeldJobs {
public:
    // How long a job may wait before it is deleted. Written as 24 hours, but
    // stored as Minutes: std::chrono converts hours to minutes (1440)
    // exactly, at compile time, so no one has to multiply by 60 by hand.
    static constexpr Minutes hold_limit = std::chrono::hours{24};

    // Holds a new job and returns its ID. Throws std::invalid_argument if
    // pages < 1: the print server should never report an empty job.
    // owner and document are taken by value, so they can be moved into the
    // stored job instead of copied a second time.
    int hold(UserId owner, std::string document, int pages, Minutes now);

    // The owner's held jobs, oldest first (FR-3). Returns a new vector of
    // copies, so the caller may keep it even after jobs are removed here.
    [[nodiscard]] std::vector<PrintJob> jobs_for(const UserId& owner) const;

    // Removes a job; returns false if no job has that ID.
    bool remove(int job_id);

    // Deletes every job held for hold_limit or longer (FR-7); returns how many.
    int expire(Minutes now);

    // jobs_.size() is an unsigned std::size_t; static_cast<int> turns it
    // into the plain int the rest of this class uses for counts.
    [[nodiscard]] int count() const { return static_cast<int>(jobs_.size()); }

private:
    // New jobs go on the end, so the vector is always in submission order.
    // That is oldest first, because the print server reports each job as it
    // arrives; jobs_for relies on this order and never sorts.
    std::vector<PrintJob> jobs_;  // in submission order
    // The ID the next held job will get. It only ever goes up, so an ID is
    // never reused, even after its job has been printed or deleted.
    int next_id_ = 1;
};
// [/snippet:jobs]

}  // namespace print_release
