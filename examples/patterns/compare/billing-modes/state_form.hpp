#pragma once

#include <memory>
#include <string>
#include <string_view>

#include "billing.hpp"
#include "strategy_form.hpp"

// The account's stage as an object: trial, active, or overdue. Unlike the
// plan, nobody outside chooses the stage; each stage decides, as it
// handles an event, which stage comes next.
namespace state_form {

using billing::Cents;
using strategy_form::PricingRule;

class AccountState;

// What an event produces: an amount due (for a month's close), and the
// next stage, or nullptr to stay in this one.
struct Transition {
    Cents due = 0;
    std::unique_ptr<AccountState> next;
};

// [snippet:state]
// By default an event is refused; each stage overrides only the events
// it allows.
// One stage of an account's life. Each event function answers "what
// happens to an account in this stage when this event arrives?", and
// returns the stage to move to. A stage never changes itself (every
// function is const); to move on, it makes a new stage object and hands it
// back, and the Account swaps it in. Transition (above this snippet) is
// the result of closing a month: the amount due, plus the next stage or
// nullptr to stay.
class AccountState {
public:
    virtual ~AccountState() = default;
    virtual std::string_view name() const = 0;
    // The name, unless a stage has more to say (Trial adds its count).
    virtual std::string describe() const { return std::string{name()}; }

    // Pure virtual: every stage must decide what closing a month means.
    virtual Transition close_month(const PricingRule& plan, int gigabytes) const = 0;
    // Not pure: the base version, in state_form.cpp, refuses the event by
    // throwing. A stage that allows the event overrides it, and returns
    // the next stage, or nullptr to stay where it is.
    virtual std::unique_ptr<AccountState> payment_failed() const;
    virtual std::unique_ptr<AccountState> payment_received() const;

protected:
    AccountState() = default;
    AccountState(const AccountState&) = default;
    AccountState& operator=(const AccountState&) = default;

    // Throws std::logic_error: "cannot <event> while <name>".
    // [[noreturn]] promises that it never returns normally (it always
    // throws), so a function that ends by calling it needs no `return`.
    [[noreturn]] void refuse(std::string_view event) const;
};

// The free first months. It handles close_month only; a payment event
// during a trial is refused by the base class.
class Trial final : public AccountState {
public:
    explicit Trial(int free_months);  // throws unless at least 1
    std::string_view name() const override { return "trial"; }
    std::string describe() const override;  // "trial (2 free months left)"
    Transition close_month(const PricingRule& plan, int gigabytes) const override;

private:
    int free_months_;  // this stage's own data; it does not exist in the others
};

// A paying account: billed each month, and allows both payment events.
class Active final : public AccountState {
public:
    std::string_view name() const override { return "active"; }
    Transition close_month(const PricingRule& plan, int gigabytes) const override;
    std::unique_ptr<AccountState> payment_failed() const override;
    std::unique_ptr<AccountState> payment_received() const override;
};

// A failed payment has not been made up yet: billed with a late fee.
class Overdue final : public AccountState {
public:
    std::string_view name() const override { return "overdue"; }
    Transition close_month(const PricingRule& plan, int gigabytes) const override;
    std::unique_ptr<AccountState> payment_failed() const override;
    std::unique_ptr<AccountState> payment_received() const override;
};
// [/snippet:state]

// [snippet:account]
// The account the billing system uses. It holds two objects behind two
// interfaces, for two different reasons: the plan, which the customer
// chooses (Strategy), and the stage, which moves by itself (State).
class Account final {
public:
    // Starts in a trial with free_months free bills, or active if
    // free_months is 0. Throws std::invalid_argument for a null plan or a
    // negative number of months.
    Account(std::unique_ptr<PricingRule> plan, int free_months);

    void change_plan(std::unique_ptr<PricingRule> plan);  // throws for null

    // Each event is passed to the current stage, and the account then
    // moves to whatever stage it hands back. close_month also throws
    // std::invalid_argument for negative usage, and then the stage stays.
    Cents close_month(int gigabytes);  // returns the amount due
    void payment_failed();             // throws std::logic_error in a trial
    void payment_received();           // throws std::logic_error in a trial

    std::string_view plan() const { return plan_->name(); }
    std::string_view status() const { return state_->name(); }
    std::string describe() const { return state_->describe(); }

private:
    // Private: no caller can set the stage; only the events can, through
    // what the stages return. Replacing state_ destroys the old stage.
    void move_to(std::unique_ptr<AccountState> next);  // stays put if null

    // Both are never null, unless this account has been moved from.
    std::unique_ptr<PricingRule> plan_;    // chosen from outside
    std::unique_ptr<AccountState> state_;  // chosen by the states
};
// [/snippet:account]

}  // namespace state_form
