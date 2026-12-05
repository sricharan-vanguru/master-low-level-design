#pragma once

#include <map>
#include <optional>
#include <string>

#include "jobs.hpp"

namespace variant_b {

using TeamId = std::string;

// [snippet:teams]
// New with answer B: which team a user is in. That is HR's information, so
// it is another outside system, reached through this interface like the
// badge system.
// `= 0` makes team_of pure virtual: TeamDirectory only says what can be
// asked, and a real HR adapter (or a test fake) derives from it and answers.
class TeamDirectory {
public:
    virtual ~TeamDirectory() = default;
    // The user's team, or an empty std::optional (std::nullopt) if the
    // user is in no team. Not being in a team is an expected answer, so it
    // is not an exception.
    [[nodiscard]] virtual std::optional<TeamId> team_of(const UserId& user) const = 0;
};
// [/snippet:teams]

// [snippet:budget]
// Answer B to Q7: one team's shared pages for the month. It also records
// who used them, because facilities still needs to see who prints a lot (G3).
class TeamBudget {
public:
    // Throws std::invalid_argument if monthly_pages is negative.
    explicit TeamBudget(int monthly_pages);

    // Never negative: 0 if the budget was lowered below what was used.
    // (std::max(0, budget - used): 100 used of a budget lowered to 50 is 0.)
    [[nodiscard]] int remaining() const;

    // Charges the team if all the pages fit, and records them against the
    // user; otherwise changes nothing. Returns true if charged. A negative
    // page count is refused. Both totals change together, so the per-user
    // numbers always add up to the team's used pages.
    [[nodiscard]] bool try_charge(const UserId& user, int pages);

    // Pages this user has charged to the team this month; 0 for a user who
    // has printed nothing (it does not add them to the map).
    [[nodiscard]] int used_by(const UserId& user) const;

    // Takes effect at once; pages already used stay used.
    // Throws std::invalid_argument if monthly_pages is negative.
    void set_monthly_pages(int monthly_pages);

private:
    int monthly_pages_;
    int used_pages_ = 0;             // the whole team's pages this month
    std::map<UserId, int> used_by_;  // the same pages, split by user (G3)
};

// Every team's budget, set by facilities. There is no default: a team
// without a budget cannot print (assumption B1, to confirm).
class TeamBudgets {
public:
    // Creates or changes a team's budget; changing it keeps the pages the
    // team has already used. Throws std::invalid_argument if negative.
    void set_budget(const TeamId& team, int monthly_pages);

    // nullptr if the team has no budget. Non-owning; valid while this
    // TeamBudgets lives (std::map never moves its elements).
    // A pointer, not a reference, because "no budget" must be possible and
    // a reference cannot be empty. The caller must check for nullptr first.
    [[nodiscard]] TeamBudget* budget_for(const TeamId& team);

private:
    // One budget per team ID. A team appears here only once facilities has
    // called set_budget for it.
    std::map<TeamId, TeamBudget> budgets_;
};
// [/snippet:budget]

}  // namespace variant_b
