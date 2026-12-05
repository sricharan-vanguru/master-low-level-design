// MOD-02 example: implementations of Money, EmailAddress, Member, and
// LateFeeService.
//
// Ownership and thread safety: see each header.
#include "email_address.hpp"
#include "late_fees.hpp"
#include "member.hpp"
#include "money.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <utility>

namespace lld::kinds {

std::string Money::text() const {
    const std::int64_t magnitude = std::llabs(cents_);
    char buffer[32];
    std::snprintf(buffer, sizeof buffer, "%s$%lld.%02lld", cents_ < 0 ? "-" : "",
                  static_cast<long long>(magnitude / 100), static_cast<long long>(magnitude % 100));
    return buffer;
}

std::optional<EmailAddress> EmailAddress::parse(std::string_view text) {
    const auto at = text.find('@');
    if (at == std::string_view::npos || at == 0 || at + 1 == text.size()) return std::nullopt;
    if (text.find('@', at + 1) != std::string_view::npos) return std::nullopt;
    return EmailAddress(std::string(text));
}

Member::Member(std::string id, std::string name, EmailAddress email)
    : id_(std::move(id)), name_(std::move(name)), email_(std::move(email)) {}

// [snippet:member-impl]
// Both functions check before they change anything, so a refused or
// rejected call leaves the balance as it was.
void Member::charge(Money amount) {
    if (amount < Money::cents(0)) throw std::invalid_argument("cannot charge a negative amount");
    // Money is immutable, so the balance is not changed in place:
    // balance_ + amount makes a new Money, which replaces the old one.
    balance_ = balance_ + amount;
}

bool Member::pay(Money amount) {
    // `amount > balance_` refuses a payment of more than is owed, which is
    // what keeps the invariant balance() >= $0.
    if (amount < Money::cents(0) || amount > balance_) return false;
    balance_ = balance_ - amount;
    return true;
}
// [/snippet:member-impl]

// [snippet:service-impl]
Money LateFeeService::fee_for(int days_late) const noexcept {
    // Days past the grace period. std::max(0, ...) turns a negative result
    // (on time, early, or within the grace days) into 0, so the fee is
    // never negative.
    const int charged_days = std::max(0, days_late - schedule_.grace_days);
    // The daily rate times the charged days, but no more than the cap:
    // std::min picks the smaller of the two Money values, using Money's <.
    return std::min(schedule_.per_day.times(charged_days), schedule_.cap);
}

// Works out the fee, then asks the member to record it. The service does
// not touch the balance itself; Member::charge applies the member's rule.
// With a schedule of non-negative amounts, such as the default one, fee_for
// never returns a negative amount, so charge does not throw.
Money LateFeeService::charge_late_return(Member& member, int days_late) const {
    const Money fee = fee_for(days_late);
    member.charge(fee);
    return fee;
}
// [/snippet:service-impl]

}  // namespace lld::kinds
