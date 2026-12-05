// MOD-01 example: member account implementation.
//
// Ownership and thread safety: see member_account.hpp.
#include "member_account.hpp"

#include <utility>

namespace lld::modeling {

MemberAccount::MemberAccount(std::string member_id, int loan_limit)
    : member_id_(std::move(member_id)), loan_limit_(loan_limit) {}

// [snippet:may-hold]
// Two rules, both must hold: the account is not blocked, and the number of
// items is no more than the limit. `<=` because holding exactly the limit
// is allowed: with a limit of 2, may_hold(2) is true and may_hold(3) false.
// A blocked account says no to every number, even 1.
bool MemberAccount::may_hold(int loans_held) const noexcept {
    return !blocked_ && loans_held <= loan_limit_;
}
// [/snippet:may-hold]

}  // namespace lld::modeling
