#pragma once

#include <map>

#include "jobs.hpp"

namespace variant_a {

// [snippet:quota]
// Answer A to Q7: every user has their own pages for the month. The
// account keeps the allowance and the pages used, and works out what is
// left from those two numbers whenever it is asked.
class QuotaAccount {
public:
    // Throws std::invalid_argument if monthly_pages is negative.
    // `explicit`: an int never turns into an account without you asking.
    explicit QuotaAccount(int monthly_pages);

    // Never negative: 0 if facilities lowered the quota below what was
    // already used this month. (It is std::max(0, allowance - used): with
    // an allowance of 300 and 400 used, that is 0, not -100.)
    [[nodiscard]] int remaining() const;

    // Charges the pages if they all fit; otherwise changes nothing. Returns
    // true if charged. A negative page count is refused (false), so it can
    // never be used to give pages back.
    [[nodiscard]] bool try_charge(int pages);

    // FR-6. Takes effect at once; pages already used stay used.
    // Throws std::invalid_argument if monthly_pages is negative.
    void set_monthly_pages(int monthly_pages);

private:
    int monthly_pages_;   // never negative: the constructor and setter check it
    int used_pages_ = 0;  // pages charged so far this month
};

// Every user's account. A user without one gets the default (500, Q7) the
// first time it is needed.
class Quotas {
public:
    explicit Quotas(int default_monthly_pages);

    // Returns the user's account, creating it with the default allowance
    // the first time, so it never fails. It returns a reference (&), so the
    // caller changes the account stored here, not a copy.
    // The reference stays valid while this Quotas lives: std::map never
    // moves its elements when others are added.
    QuotaAccount& account_for(const UserId& user);

private:
    int default_pages_;
    // One account per user, looked up by user ID; owned by value.
    std::map<UserId, QuotaAccount> accounts_;
};
// [/snippet:quota]

}  // namespace variant_a
