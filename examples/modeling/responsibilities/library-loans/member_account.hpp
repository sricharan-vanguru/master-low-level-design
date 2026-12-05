// MOD-01 example: a member's account knows the member's standing.
//
// Ownership: a value type. Thread safety: none; use from one thread.
#pragma once

#include <string>

namespace lld::modeling {

// [snippet:account]
// Knows: who the member is, how many items they may borrow at once, and
// whether the account is blocked (for example, for unpaid fines).
// Does: answers "may this member hold N items at once?"; blocks and unblocks.
class MemberAccount {
public:
    // loan_limit is the most items the member may hold at the same time.
    // A new account starts unblocked. The constructor does not check its
    // arguments.
    MemberAccount(std::string member_id, int loan_limit);

    [[nodiscard]] const std::string& id() const noexcept { return member_id_; }
    // True if the member is not blocked and loans_held is within the limit.
    // The caller says how many items the member would hold; the account
    // does not know about loans (see may_hold in member_account.cpp).
    [[nodiscard]] bool may_hold(int loans_held) const noexcept;

    // noexcept: setting a bool cannot fail.
    void block() noexcept { blocked_ = true; }
    void unblock() noexcept { blocked_ = false; }

private:
    std::string member_id_;
    int loan_limit_;
    bool blocked_ = false;
};
// [/snippet:account]

}  // namespace lld::modeling
