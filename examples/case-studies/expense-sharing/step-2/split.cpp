#include "split.hpp"

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <optional>
#include <stdexcept>

namespace expenses {

std::string to_string(Reason reason) {
    switch (reason) {
        case Reason::amount_not_positive: return "amount not positive";
        case Reason::amount_too_large: return "amount too large";
        case Reason::unknown_member: return "unknown member";
        case Reason::empty_split: return "empty split";
        case Reason::duplicate_member: return "duplicate member";
        case Reason::negative_part: return "negative part";
        case Reason::exact_sum_mismatch: return "exact parts do not add up";
        case Reason::percent_sum_mismatch: return "percents do not add up to 100";
        case Reason::same_member: return "same member";
        case Reason::unknown_currency: return "unknown currency";
        case Reason::rounds_to_zero: return "rounds to zero";
    }
    return "unknown reason";
}

// [snippet:allocate]
std::vector<Money> allocate(Money total, const std::vector<std::int64_t>& weights) {
    const std::int64_t weight_sum = std::accumulate(weights.begin(), weights.end(), std::int64_t{0});
    if (weight_sum <= 0) throw std::invalid_argument("allocate needs a positive sum of weights");

    std::vector<Money> parts(weights.size());
    // lost[i] is the fraction of a cent that rounding down took from part
    // i, counted in 1/weight_sum of a cent, so it is an exact integer.
    std::vector<std::int64_t> lost(weights.size());
    std::int64_t given = 0;
    for (std::size_t i = 0; i < weights.size(); ++i) {
        const std::int64_t scaled = total.cents * weights[i];
        parts[i] = cents(scaled / weight_sum);  // integer division rounds down here (all >= 0)
        lost[i] = scaled % weight_sum;
        given += parts[i].cents;
    }

    // Put the part indices in order of most lost first. stable_sort keeps
    // equal losses in list order, which is the tie rule: earlier wins.
    std::vector<std::size_t> order(weights.size());
    std::iota(order.begin(), order.end(), std::size_t{0});  // 0, 1, 2, ...
    std::stable_sort(order.begin(), order.end(),
                     [&lost](std::size_t a, std::size_t b) { return lost[a] > lost[b]; });

    // The losses add up to exactly (total - given) whole cents, and each
    // is under one cent, so fewer cents are left than there are parts. A
    // part with weight 0 lost nothing, so it never gets one: there are
    // always more parts that lost something than cents to give out.
    const auto left_over = static_cast<std::size_t>(total.cents - given);
    for (std::size_t k = 0; k < left_over; ++k) parts[order[k]].cents += 1;
    return parts;
}
// [/snippet:allocate]

namespace {

Rejection reject(Reason reason, std::string detail) { return {reason, std::move(detail)}; }

bool is_member(const std::vector<MemberId>& members, const MemberId& who) {
    return std::find(members.begin(), members.end(), who) != members.end();
}

// The names a split mentions, in its order, whichever kind of split it is.
std::vector<MemberId> named_in(const Split& split) {
    // std::get_if gives a pointer to the alternative the variant holds,
    // or nullptr when it holds another one.
    if (const auto* equal = std::get_if<Equal>(&split)) return equal->among;
    std::vector<MemberId> names;
    if (const auto* exact = std::get_if<Exact>(&split)) {
        for (const auto& [member, part] : exact->parts) names.push_back(member);
    } else if (const auto* percent = std::get_if<Percent>(&split)) {
        for (const auto& [member, share] : percent->parts) names.push_back(member);
    }
    return names;
}

// Whether values, all >= 0, add up to exactly target. A value bigger than
// what is still left means too much. Comparing before subtracting also
// means a huge value cannot overflow.
bool adds_up_to(const std::vector<std::int64_t>& values, std::int64_t target) {
    std::int64_t left = target;
    for (const std::int64_t value : values) {
        if (value > left) return false;
        left -= value;
    }
    return left == 0;
}

}  // namespace

// [snippet:split-expense]
SplitResult split_expense(const Expense& expense, const std::vector<MemberId>& members,
                          const RateTable& rates) {
    // 1. Checks that do not depend on the kind of split. Each returns at
    //    the first problem, so the user hears about one thing at a time.
    if (expense.amount <= Money{}) {
        return reject(Reason::amount_not_positive, "The amount must be more than zero.");
    }
    if (expense.amount > max_amount) {
        return reject(Reason::amount_too_large, "The amount is over " + to_string(max_amount) + ".");
    }
    // Convert the total now, so that an unknown currency is refused early.
    // The converted total is checked and used in part 3 below.
    const std::optional<Money> base_total = rates.to_base(expense.amount, expense.currency);
    if (!base_total) {
        return reject(Reason::unknown_currency,
                      "There is no fixed rate from " + expense.currency + " to " + rates.base() + ".");
    }
    if (!is_member(members, expense.paid_by)) {
        return reject(Reason::unknown_member, expense.paid_by + " is not in the group.");
    }
    const std::vector<MemberId> names = named_in(expense.split);
    if (names.empty()) return reject(Reason::empty_split, "Nobody shares this expense.");
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (!is_member(members, names[i])) {
            return reject(Reason::unknown_member, names[i] + " is not in the group.");
        }
        // A name seen earlier in the list: the split would be ambiguous.
        if (std::find(names.begin(), names.begin() + static_cast<std::ptrdiff_t>(i), names[i]) !=
            names.begin() + static_cast<std::ptrdiff_t>(i)) {
            return reject(Reason::duplicate_member, names[i] + " is listed twice.");
        }
    }

    // 2. The rule for each kind of split turns it into one weight per name.
    std::vector<std::int64_t> weights;
    if (std::holds_alternative<Equal>(expense.split)) {
        weights.assign(names.size(), 1);  // everyone weighs the same
    } else if (const auto* exact = std::get_if<Exact>(&expense.split)) {
        for (const auto& [member, part] : exact->parts) {
            if (part < Money{}) return reject(Reason::negative_part, member + "'s part is negative.");
            weights.push_back(part.cents);
        }
        if (!adds_up_to(weights, expense.amount.cents)) {
            return reject(Reason::exact_sum_mismatch, "The parts must add up to " +
                                                          to_string(expense.amount) + " " +
                                                          expense.currency + ".");
        }
        // Step 1 used the parts as they were. Now they may be in another
        // currency, so they become weights for sharing the base total.
        // For an expense in the base currency the result is still exactly
        // the parts: total * part / total divides with nothing left over.
    } else if (const auto* percent = std::get_if<Percent>(&expense.split)) {
        for (const auto& [member, share] : percent->parts) {
            if (share < 0) return reject(Reason::negative_part, member + "'s percent is negative.");
            weights.push_back(share);
        }
        if (!adds_up_to(weights, 100)) {
            return reject(Reason::percent_sum_mismatch, "The percents must add up to 100.");
        }
    }

    // 3. The converted total, rounded once by to_base, is what the payer
    //    is credited and what the shares must add up to.
    if (*base_total == Money{}) {
        return reject(Reason::rounds_to_zero,
                      "The amount is less than half a cent in " + rates.base() + ".");
    }
    if (*base_total > max_amount) {
        return reject(Reason::amount_too_large,
                      "The amount is over " + to_string(max_amount) + " " + rates.base() + ".");
    }

    // 4. Every kind of split shares out the base total by the one rounding
    //    rule in allocate, so the shares add up to it exactly.
    const std::vector<Money> parts = allocate(*base_total, weights);
    Accepted accepted{*base_total, {}};
    for (std::size_t i = 0; i < names.size(); ++i) accepted.shares.push_back({names[i], parts[i]});
    return accepted;
}
// [/snippet:split-expense]

}  // namespace expenses
