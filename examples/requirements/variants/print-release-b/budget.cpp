#include "budget.hpp"

#include <algorithm>
#include <stdexcept>

namespace variant_b {

namespace {
int checked(int monthly_pages) {
    if (monthly_pages < 0) throw std::invalid_argument("a budget cannot be negative");
    return monthly_pages;
}
}  // namespace

TeamBudget::TeamBudget(int monthly_pages) : monthly_pages_(checked(monthly_pages)) {}

int TeamBudget::remaining() const { return std::max(0, monthly_pages_ - used_pages_); }

bool TeamBudget::try_charge(const UserId& user, int pages) {
    if (pages < 0 || pages > remaining()) return false;
    used_pages_ += pages;
    used_by_[user] += pages;
    return true;
}

int TeamBudget::used_by(const UserId& user) const {
    const auto found = used_by_.find(user);
    return found == used_by_.end() ? 0 : found->second;
}

void TeamBudget::set_monthly_pages(int monthly_pages) { monthly_pages_ = checked(monthly_pages); }

void TeamBudgets::set_budget(const TeamId& team, int monthly_pages) {
    const auto found = budgets_.find(team);
    if (found == budgets_.end()) {
        budgets_.emplace(team, TeamBudget{monthly_pages});
    } else {
        found->second.set_monthly_pages(monthly_pages);
    }
}

TeamBudget* TeamBudgets::budget_for(const TeamId& team) {
    const auto found = budgets_.find(team);
    return found == budgets_.end() ? nullptr : &found->second;
}

}  // namespace variant_b
