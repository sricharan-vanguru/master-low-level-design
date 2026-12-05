#pragma once

#include <map>

#include "jobs.hpp"

namespace print_release {

// [snippet:quota]
// The pages a job uses from its owner's quota. Assumption A3 (Q8): a colour
// page counts the same as a black-and-white page. If finance decides
// otherwise, PrintJob gains a colour page count and only this function
// (and its tests) change.
// `inline` lets a function be defined in a header that several .cpp files
// include, without the linker seeing it as defined twice.
[[nodiscard]] inline int pages_charged(const PrintJob& job) { return job.pages; }

// One user's pages for the current month (FR-4, FR-5). It keeps three
// numbers and works out what is left from them, rather than storing a
// "remaining" number that could drift out of step with the others.
class QuotaAccount {
public:
    // `explicit` stops a plain int from turning into a QuotaAccount by
    // accident; you have to write QuotaAccount(500).
    explicit QuotaAccount(int monthly_pages) : monthly_pages_(monthly_pages) {}

    // The month's allowance, plus any extra granted, minus what has been
    // used. For example 500 + 20 - 480 = 40.
    [[nodiscard]] int remaining() const { return monthly_pages_ + extra_pages_ - used_pages_; }

    // Charges the pages if they all fit; otherwise changes nothing. Returns
    // true if the pages were charged. [[nodiscard]] because ignoring the
    // answer would mean printing without knowing whether it was paid for.
    [[nodiscard]] bool try_charge(int pages);

    // Facilities gives the user more pages for this month only (FR-5).
    void grant_extra(int pages) { extra_pages_ += pages; }

    // Assumption A6 (Q21): extra pages do not carry into the next month.
    // Both counters go back to zero; the monthly allowance stays the same.
    void start_new_month() {
        used_pages_ = 0;
        extra_pages_ = 0;
    }

private:
    int monthly_pages_;    // the normal allowance, fixed when the account is made
    int extra_pages_ = 0;  // granted this month by facilities
    int used_pages_ = 0;   // charged this month by printed jobs
};

// Every user's account. A user without an account gets the default quota
// the first time it is needed.
class Quotas {
public:
    explicit Quotas(int default_monthly_pages) : default_pages_(default_monthly_pages) {}

    // Returns the user's account, creating it with the default allowance if
    // it does not exist yet, so this never fails. It returns a reference (&):
    // the caller changes the account stored here, not a copy of it.
    // The reference stays valid while this Quotas lives: std::map never
    // moves its elements when others are added.
    QuotaAccount& account_for(const UserId& user);

private:
    int default_pages_;
    // One account per user ID, looked up by the ID. Quotas owns the
    // accounts by value.
    std::map<UserId, QuotaAccount> accounts_;
};
// [/snippet:quota]

}  // namespace print_release
