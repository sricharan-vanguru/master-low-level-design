#pragma once

#include <map>
#include <optional>
#include <vector>

#include "money.hpp"
#include "split.hpp"

namespace expenses {

// [snippet:group]
// Money handed from one member to another to pay back what they owe.
struct Transfer {
    MemberId from;
    MemberId to;
    Money amount;
    friend bool operator==(const Transfer&, const Transfer&) = default;
};

// Each member's net position. Positive: the group owes them. Negative:
// they owe the group. A std::map keeps the members sorted by name, so
// anything that walks the balances does so in the same order every run.
using Balances = std::map<MemberId, Money>;

// A group of people who share expenses. It owns its member list, its
// fixed rates, and the balances, all plain values. Balances and transfers
// are in the base currency. It keeps balances, not a list of past
// expenses, because nothing in this step needs the history.
//
// Invariant: the balances add up to exactly zero. Every change it makes
// adds to one member exactly what it takes from others, and a change it
// refuses touches nothing.
class Group {
public:
    // Throws std::invalid_argument for an empty list, an empty name, or a
    // name listed twice: a group set up wrong is a bug in the caller, not
    // something a user typed into one expense.
    Group(std::vector<MemberId> members, RateTable rates);

    [[nodiscard]] const std::vector<MemberId>& members() const { return members_; }
    [[nodiscard]] const Balances& balances() const { return balances_; }
    [[nodiscard]] const Currency& base_currency() const { return rates_.base(); }

    // Splits the expense, credits the payer with the whole amount in the
    // base currency, and debits each person their share. Returns the
    // accepted expense, or the rejection and leaves the balances as they
    // were.
    [[nodiscard]] SplitResult add_expense(const Expense& expense);

    // Records money paid back, in the base currency. Returns no value when it is accepted, or
    // the reason it was refused: an unknown member, paying oneself, or an
    // amount that is not positive or is over max_amount.
    [[nodiscard]] std::optional<Rejection> record_transfer(const Transfer& transfer);

private:
    std::vector<MemberId> members_;
    RateTable rates_;
    Balances balances_;
};
// [/snippet:group]

// The sum of all balances. Zero for every Group; the tests check it.
[[nodiscard]] Money sum_of(const Balances& balances);

// [snippet:settle-up-decl]
// Suggests transfers that bring every balance to zero, using the greedy
// rule: the member who owes the most pays the member owed the most as
// much as settles one of them, and that repeats. Each transfer settles at
// least one member, so n members need at most n - 1 transfers.
//
// Greedy is fast and usually good, but not always the fewest: when the
// group splits into smaller sets whose balances add up to zero on their
// own, settling each set apart can need fewer. Finding the true minimum
// is NP-hard in general, so the suggestion is "few", not "fewest".
//
// Ties go to the member whose name sorts first. Throws
// std::invalid_argument if the balances do not add up to zero.
[[nodiscard]] std::vector<Transfer> settle_up(const Balances& balances);
// [/snippet:settle-up-decl]

}  // namespace expenses
