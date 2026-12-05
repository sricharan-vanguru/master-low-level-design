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
// One held document. New in this version: first_page, so that after a jam
// the job can remember where to start again. A 10-page job jammed after 4
// pages becomes first_page 5, pages 6: pages 5 to 10 are still to print.
struct PrintJob {
    int id = 0;
    UserId owner;
    std::string document;
    int first_page = 1;  // the next page to print; more than 1 after an interruption
    int pages = 0;       // pages still to print
    Minutes submitted_at{0};  // never changed by a jam, so expiry counts from here
};

// Jobs reported by the print server, held until released or expired.
// Owns the jobs by value in one vector; callers only ever get copies.
// Invariant I-6: every held job has at least one page left to print.
// hold refuses pages < 1 and keep_unprinted refuses to leave 0 pages, so
// no member function can break I-6.
class HeldJobs {
public:
    // 24 hours, stored as minutes (1440); std::chrono does the conversion.
    static constexpr Minutes hold_limit = std::chrono::hours{24};

    // Holds a new job and returns its ID. Throws std::invalid_argument if
    // pages < 1.
    int hold(UserId owner, std::string document, int pages, Minutes now);

    // The owner's held jobs, oldest first.
    [[nodiscard]] std::vector<PrintJob> jobs_for(const UserId& owner) const;

    // Removes a job; returns false if no job has that ID.
    bool remove(int job_id);

    // FR-9: the first `pages_printed` pages of the job came out; the rest stay
    // held. Throws std::logic_error, changing nothing, unless the job exists
    // and 0 <= pages_printed < its pages.
    void keep_unprinted(int job_id, int pages_printed);

    // Deletes every job held for hold_limit or longer, counted from when it
    // was first submitted; returns how many.
    int expire(Minutes now);

    [[nodiscard]] int count() const { return static_cast<int>(jobs_.size()); }

private:
    std::vector<PrintJob> jobs_;  // in submission order
    int next_id_ = 1;             // only goes up, so an ID is never reused
};
// [/snippet:jobs]

}  // namespace print_release
