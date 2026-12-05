#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "money.hpp"

namespace expenses {

// A member is known by a name that is unique in the group.
using MemberId = std::string;

// [snippet:split]
// The three ways to split an expense. Each holds only the data its rule
// needs, and the members are listed in the order the user gave them,
// because that order breaks ties when cents are left over.
struct Equal {
    std::vector<MemberId> among;
};
struct Exact {
    std::vector<std::pair<MemberId, Money>> parts;  // each part in cents
};
struct Percent {
    std::vector<std::pair<MemberId, int>> parts;  // whole percents, 0 to 100
};

// A Split is exactly one of the three. A std::variant, not a Strategy
// class hierarchy: the set of rules is closed and small, the validation
// has to know which rule it is checking, and a variant is a plain value
// that copies like any other, with no owning pointer and no virtual calls.
// A hierarchy would earn its place only if new rules were added by code
// that cannot edit this file.
using Split = std::variant<Equal, Exact, Percent>;
// [/snippet:split]

// [snippet:expense]
// One expense: who paid, how much, and how it is shared. The payer does
// not have to be one of the people it is shared among.
struct Expense {
    std::string description;
    MemberId paid_by;
    Money amount;
    Split split;
};

// One member's part of an expense.
struct Share {
    MemberId member;
    Money amount;
    friend bool operator==(const Share&, const Share&) = default;
};
using Shares = std::vector<Share>;
// [/snippet:expense]

// [snippet:rejection]
// Why an expense or a transfer was refused. The caller gets the reason as
// a value, to show the user or to test, and the group is left unchanged.
enum class Reason {
    amount_not_positive,
    amount_too_large,
    unknown_member,
    empty_split,
    duplicate_member,
    negative_part,
    exact_sum_mismatch,
    percent_sum_mismatch,
    same_member,
};

struct Rejection {
    Reason reason;
    std::string detail;  // a sentence for a person, naming what was wrong
};

[[nodiscard]] std::string to_string(Reason reason);

// Either the shares of an accepted expense, or why it was refused.
using SplitResult = std::variant<Shares, Rejection>;
// [/snippet:rejection]

// [snippet:allocate-decl]
// Divides total into parts in proportion to weights, in whole cents, so
// that the parts always add up to exactly total.
//
// Each part first gets the rounded-down share total * weight / sum. The
// cents left over (fewer than the number of parts) go one each to the
// parts that lost the largest fraction of a cent; when two lost the same
// fraction, the one earlier in the list gets the cent. The result depends
// only on the arguments and their order, never on memory addresses, hash
// order, or chance, so the same expense always splits the same way.
//
// Expects total >= 0, every weight >= 0, and a positive sum of weights,
// with total * weight inside std::int64_t; split_expense checks all of
// that before calling it.
[[nodiscard]] std::vector<Money> allocate(Money total, const std::vector<std::int64_t>& weights);
// [/snippet:allocate-decl]

// Checks an expense against the group's members and works out each
// person's share, or says why it cannot. Pure: it changes nothing.
[[nodiscard]] SplitResult split_expense(const Expense& expense,
                                        const std::vector<MemberId>& members);

}  // namespace expenses
