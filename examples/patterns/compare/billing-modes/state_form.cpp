#include "state_form.hpp"

#include <stdexcept>
#include <utility>

namespace state_form {

std::unique_ptr<AccountState> AccountState::payment_failed() const {
    refuse("record a failed payment");
}

std::unique_ptr<AccountState> AccountState::payment_received() const {
    refuse("record a payment");
}

void AccountState::refuse(std::string_view event) const {
    throw std::logic_error{"cannot " + std::string{event} + " while " + std::string{name()}};
}

// [snippet:states-impl]
// A trial must have at least one free month left; "a trial with 0 free
// months" would be an active account, and is refused.
Trial::Trial(int free_months) : free_months_{free_months} {
    if (free_months < 1) {
        throw std::invalid_argument{"a trial needs at least one free month"};
    }
}

// "trial (2 free months left)", or "month" for exactly 1. The ?: picks
// the singular or plural ending.
std::string Trial::describe() const {
    return "trial (" + std::to_string(free_months_) +
           (free_months_ == 1 ? " free month left)" : " free months left)");
}

// A trial month is free (due 0), whatever the plan, so the plan is not
// used and its name is left in a comment. Usage is still checked: negative
// usage throws std::invalid_argument, as in every other stage.
// `return {0, ...}` builds a Transition: due 0, and the next stage.
// This stage cannot count itself down (the function is const), so it
// makes a new Trial with one month fewer, or an Active after the last free
// month; the account replaces this stage with it.
Transition Trial::close_month(const PricingRule& /*plan*/, int gigabytes) const {
    billing::require_usage(gigabytes);
    if (free_months_ == 1) {
        return {0, std::make_unique<Active>()};  // the trial ends by itself
    }
    return {0, std::make_unique<Trial>(free_months_ - 1)};
}

// The normal bill: the plan's charge, capped and taxed, by bill_total
// (which also refuses negative usage). nullptr: stay active.
Transition Active::close_month(const PricingRule& plan, int gigabytes) const {
    return {strategy_form::bill_total(plan, gigabytes), nullptr};
}

// A failed payment makes an active account overdue.
std::unique_ptr<AccountState> Active::payment_failed() const {
    return std::make_unique<Overdue>();
}

// Paying while active changes nothing: stay active.
std::unique_ptr<AccountState> Active::payment_received() const { return nullptr; }

// The same bill as Active, plus the late fee, which is added after tax
// (so it is not taxed). It stays overdue until a payment arrives.
Transition Overdue::close_month(const PricingRule& plan, int gigabytes) const {
    return {strategy_form::bill_total(plan, gigabytes) + billing::late_fee, nullptr};
}

// Another failed payment: still overdue.
std::unique_ptr<AccountState> Overdue::payment_failed() const { return nullptr; }

// A payment clears the debt: back to active.
std::unique_ptr<AccountState> Overdue::payment_received() const {
    return std::make_unique<Active>();
}
// [/snippet:states-impl]

namespace {
std::unique_ptr<PricingRule> require_plan(std::unique_ptr<PricingRule> plan) {
    if (!plan) {
        throw std::invalid_argument{"an account needs a pricing plan"};
    }
    return plan;
}

std::unique_ptr<AccountState> first_state(int free_months) {
    if (free_months < 0) {
        throw std::invalid_argument{"free months cannot be negative"};
    }
    if (free_months == 0) {
        return std::make_unique<Active>();
    }
    return std::make_unique<Trial>(free_months);
}
}  // namespace

// [snippet:account-impl]
Account::Account(std::unique_ptr<PricingRule> plan, int free_months)
    : plan_{require_plan(std::move(plan))}, state_{first_state(free_months)} {}

void Account::change_plan(std::unique_ptr<PricingRule> plan) {
    plan_ = require_plan(std::move(plan));
}

Cents Account::close_month(int gigabytes) {
    Transition step = state_->close_month(*plan_, gigabytes);
    move_to(std::move(step.next));
    return step.due;
}

void Account::payment_failed() { move_to(state_->payment_failed()); }

void Account::payment_received() { move_to(state_->payment_received()); }

void Account::move_to(std::unique_ptr<AccountState> next) {
    if (next) {
        state_ = std::move(next);
    }
}
// [/snippet:account-impl]

}  // namespace state_form
