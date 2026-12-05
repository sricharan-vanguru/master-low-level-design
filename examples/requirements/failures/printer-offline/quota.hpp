#pragma once

#include <map>

#include "jobs.hpp"

namespace print_release {

// [snippet:quota]
// Assumption A3 (Q8): a colour page counts the same as a black-and-white page.
// job.pages is the pages still to print, so the rest of a jammed job costs
// only what is left of it.
[[nodiscard]] inline int pages_charged(const PrintJob& job) { return job.pages; }

// One user's pages for the current month.
// Invariant I-4: 0 <= used pages <= monthly pages + extra pages.
// Every member function that changes a number checks first and either
// keeps I-4 or refuses, so remaining() can never be negative.
class QuotaAccount {
public:
    // Throws std::invalid_argument if monthly_pages < 0.
    explicit QuotaAccount(int monthly_pages);

    // The allowance plus extra pages, minus what is used. Never negative,
    // because of I-4.
    [[nodiscard]] int remaining() const { return monthly_pages_ + extra_pages_ - used_pages_; }

    // Charges the pages if they all fit; otherwise changes nothing. Returns
    // true if charged; a negative count is refused (false).
    [[nodiscard]] bool try_charge(int pages);

    // Gives back pages that were charged but not printed. Throws
    // std::logic_error, changing nothing, unless 0 <= pages <= used pages.
    // A larger refund would make used pages negative and break I-4; that
    // can only come from a bug, so it is an exception, not a false.
    void refund(int pages);

    // Throws std::invalid_argument, changing nothing, if pages < 0.
    void grant_extra(int pages);

private:
    int monthly_pages_;
    int extra_pages_ = 0;
    int used_pages_ = 0;
};

// Every user's account; a new user gets the default quota.
class Quotas {
public:
    explicit Quotas(int default_monthly_pages) : default_pages_(default_monthly_pages) {}

    // The user's account, created with the default allowance the first
    // time. A reference, so the caller changes the stored account.
    // The reference stays valid while this Quotas lives (std::map never
    // moves its elements when others are added).
    QuotaAccount& account_for(const UserId& user);

private:
    int default_pages_;
    std::map<UserId, QuotaAccount> accounts_;
};
// [/snippet:quota]

}  // namespace print_release
