// CPP-07 example: choosing between values, unique_ptr, and shared_ptr.
//
// Ownership:
//   - LoanRegistry exclusively owns its FeePolicy (std::unique_ptr), because
//     the policy is polymorphic and has exactly one owner.
//   - LoanRules are immutable and shared (std::shared_ptr<const LoanRules>)
//     by the registry and by every loan opened under them. Old rules are
//     destroyed when the last loan using them is closed.
//   - Loans are plain values owned by the registry.
// Thread safety: none.
#pragma once

#include <map>
#include <memory>
#include <string>
#include <utility>

namespace lld::smart {

// [snippet:fee-policy]
// An interface: "something that can work out a late fee". The registry
// holds one through a pointer to this base class and does not know which
// kind it has. `virtual` means a call goes to the version in the actual
// object's class; `= 0` means this class has no version of its own, so a
// FeePolicy by itself cannot be created, only a class derived from it.
class FeePolicy {
public:
    // Virtual, so that deleting a FlatFee through a FeePolicy pointer (as
    // std::unique_ptr<FeePolicy> does) runs FlatFee's destructor too.
    virtual ~FeePolicy() = default;
    [[nodiscard]] virtual int fee_for(int days_late) const = 0;
};

// The same fee for every day late: 3 days at 10 per day is 30.
// `: public FeePolicy` makes FlatFee one kind of FeePolicy, and `override`
// asks the compiler to check that fee_for really replaces the base version.
class FlatFee : public FeePolicy {
public:
    explicit FlatFee(int per_day) : per_day_(per_day) {}
    [[nodiscard]] int fee_for(int days_late) const override { return days_late * per_day_; }

private:
    int per_day_;
};

// No fee for the first `grace_days` days late, then `per_day` for each day
// after that. With grace 2 and 10 per day: 2 days late costs 0, 3 days
// late costs (3 - 2) * 10 = 10.
class GracePeriodFee : public FeePolicy {
public:
    GracePeriodFee(int grace_days, int per_day) : grace_days_(grace_days), per_day_(per_day) {}
    // `a ? b : c` is "if a, then b, otherwise c".
    [[nodiscard]] int fee_for(int days_late) const override {
        return days_late <= grace_days_ ? 0 : (days_late - grace_days_) * per_day_;
    }

private:
    int grace_days_;
    int per_day_;
};
// [/snippet:fee-policy]

// [snippet:rules]
// Plain data: how long a loan lasts and how often it can be renewed. A
// struct with public members, because any pair of values is valid.
struct LoanRules {
    int max_days = 21;
    int max_renewals = 2;
};

// A loan remembers the rules in force when it was opened.
// It holds a std::shared_ptr to them, so the loan is one of the rules'
// owners: the rules stay alive at least as long as this loan does, even
// after the registry has moved on to newer rules. `const LoanRules` means
// no owner can change the shared rules.
class Loan {
public:
    // Both parameters are taken by value and then moved into the members
    // (std::move hands over the contents instead of copying them again).
    // Moving a shared_ptr transfers its share without touching the count.
    Loan(std::string title, std::shared_ptr<const LoanRules> rules)
        : title_(std::move(title)), rules_(std::move(rules)) {}

    [[nodiscard]] const std::string& title() const noexcept { return title_; }
    // *rules_ follows the pointer to the shared object and returns a
    // read-only reference to it. Safe because rules_ is never null.
    [[nodiscard]] const LoanRules& rules() const noexcept { return *rules_; }

private:
    std::string title_;
    std::shared_ptr<const LoanRules> rules_;  // shared, never null
};
// [/snippet:rules]

// [snippet:registry]
// Opens and closes loans, and works out late fees with whichever fee
// policy it currently owns. The member types say who owns what: one
// policy owned alone (unique_ptr), the current rules shared with the loans
// opened under them (shared_ptr), and the loans themselves held by value.
class LoanRegistry {
public:
    // Takes ownership of the policy (a sink: pass with std::move).
    // Throws std::invalid_argument if the policy is null.
    LoanRegistry(std::unique_ptr<FeePolicy> policy, LoanRules rules);

    // Replaces the policy; the old one is destroyed here.
    void set_fee_policy(std::unique_ptr<FeePolicy> policy);
    // New loans use the new rules; open loans keep the rules they had.
    void update_rules(LoanRules rules);

    int open_loan(std::string title);  // returns the loan's ID
    // Removes the loan; returns false if there was no loan with that ID.
    bool close_loan(int id);

    // The loan with this ID, or nullptr if there is none. The pointer only
    // lets the caller look: the registry still owns the loan.
    [[nodiscard]] const Loan* find(int id) const;
    // `->` calls through the pointer; whichever policy object policy_
    // owns (FlatFee or GracePeriodFee) does the calculation.
    [[nodiscard]] int fee_for(int days_late) const { return policy_->fee_for(days_late); }
    // Shares the current rules with the caller.
    // Returning a copy of the shared_ptr makes the caller one more owner.
    [[nodiscard]] std::shared_ptr<const LoanRules> current_rules() const { return rules_; }

private:
    std::unique_ptr<FeePolicy> policy_;       // exclusive owner, never null
    std::shared_ptr<const LoanRules> rules_;  // shared with open loans
    std::map<int, Loan> loans_;               // values, owned here; ID to loan
    int next_id_ = 1;
};
// [/snippet:registry]

}  // namespace lld::smart
