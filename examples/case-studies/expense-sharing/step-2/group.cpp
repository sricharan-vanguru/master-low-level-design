#include "group.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace expenses {

Group::Group(std::vector<MemberId> members, RateTable rates)
    : members_(std::move(members)), rates_(std::move(rates)) {
    if (members_.empty()) throw std::invalid_argument("a group needs at least one member");
    for (const MemberId& member : members_) {
        if (member.empty()) throw std::invalid_argument("a member needs a name");
        // try_emplace adds the member with a zero balance; .second is
        // false when the name was already there.
        if (!balances_.try_emplace(member, Money{}).second) {
            throw std::invalid_argument(member + " is listed twice");
        }
    }
}

// [snippet:add-expense]
SplitResult Group::add_expense(const Expense& expense) {
    SplitResult result = split_expense(expense, members_, rates_);
    // Refused: return the rejection before anything is changed.
    if (std::holds_alternative<Rejection>(result)) return result;

    // The shares add up to the base amount (split_expense promises it), so
    // the credit and the debits cancel out and the balances still sum to
    // exactly zero. The base amount was rounded once from the expense's
    // currency; that rounding (at most half a cent) is between the group
    // and the outside world, and no member gains or loses it against
    // another, because the payer is credited the same rounded number that
    // the shares add up to.
    const Accepted& accepted = std::get<Accepted>(result);
    balances_[expense.paid_by] += accepted.base_amount;
    for (const Share& share : accepted.shares) balances_[share.member] -= share.amount;
    return result;
}
// [/snippet:add-expense]

std::optional<Rejection> Group::record_transfer(const Transfer& transfer) {
    if (!balances_.contains(transfer.from)) {
        return Rejection{Reason::unknown_member, transfer.from + " is not in the group."};
    }
    if (!balances_.contains(transfer.to)) {
        return Rejection{Reason::unknown_member, transfer.to + " is not in the group."};
    }
    if (transfer.from == transfer.to) {
        return Rejection{Reason::same_member, "A member cannot pay themselves."};
    }
    if (transfer.amount <= Money{}) {
        return Rejection{Reason::amount_not_positive, "The amount must be more than zero."};
    }
    if (transfer.amount > max_amount) {
        return Rejection{Reason::amount_too_large, "The amount is over " + to_string(max_amount) + "."};
    }
    // The payer is owed more (or owes less) by what they paid; the
    // receiver by the same amount less. Zero-sum, like an expense.
    balances_[transfer.from] += transfer.amount;
    balances_[transfer.to] -= transfer.amount;
    return std::nullopt;  // accepted
}

Money sum_of(const Balances& balances) {
    Money sum;
    for (const auto& [member, balance] : balances) sum += balance;
    return sum;
}

// [snippet:settle-up]
std::vector<Transfer> settle_up(const Balances& balances) {
    if (sum_of(balances) != Money{}) throw std::invalid_argument("balances must add up to zero");

    Balances left = balances;  // a copy: the suggestion changes nothing real
    std::vector<Transfer> plan;
    while (true) {
        // Find the largest creditor and the largest debtor. The map walks
        // names in sorted order and only a strictly larger amount replaces
        // the one found, so on a tie the first name wins.
        auto creditor = left.end();
        auto debtor = left.end();
        for (auto it = left.begin(); it != left.end(); ++it) {
            const Money balance = it->second;
            if (balance > Money{} && (creditor == left.end() || balance > creditor->second)) {
                creditor = it;
            }
            if (balance < Money{} && (debtor == left.end() || balance < debtor->second)) {
                debtor = it;
            }
        }
        // The balances add up to zero, so if nobody is owed, nobody owes.
        if (creditor == left.end()) break;

        // Pay as much as settles the smaller of the two; that one is now
        // at zero, and the other is closer to it.
        const Money amount = std::min(creditor->second, -debtor->second);
        plan.push_back({debtor->first, creditor->first, amount});
        creditor->second -= amount;
        debtor->second += amount;
    }
    return plan;
}
// [/snippet:settle-up]

}  // namespace expenses
