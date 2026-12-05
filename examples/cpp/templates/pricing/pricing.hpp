// CPP-13 example: one pricing job written two ways. Prices are whole cents.
//
// Runtime form: a PricingRule interface with virtual price(); the rule can be
// chosen and replaced while the program runs.
// Compile-time form: function and class templates constrained by the
// PricingRuleLike concept; the rule type is fixed when the code is compiled.
//
// Ownership: RuntimeCheckout owns its rule through std::unique_ptr;
// Checkout<Rule> owns its rule by value. Both own their scanned prices.
// Thread safety: none; one thread at a time per checkout.
#pragma once

#include <concepts>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace lld::templates {

// [snippet:runtime]
// Interface: how one item's price is adjusted. It has no data and no code of
// its own; each derived class (PercentOff, NoDiscount, ...) supplies price().
// Code that holds a PricingRule* or PricingRule& calls price() without
// knowing which class it really has: the object decides, at run time.
class PricingRule {
public:
    // Virtual destructor: deleting a derived rule through a PricingRule
    // pointer (which unique_ptr<const PricingRule> does) runs the derived
    // class's destructor too.
    virtual ~PricingRule() = default;
    // Takes the item's normal price in cents and returns the price to
    // charge. `virtual ... = 0` makes it "pure": PricingRule has no version,
    // every concrete rule must override it, and no plain PricingRule object
    // can be created.
    [[nodiscard]] virtual int price(int base_cents) const = 0;

protected:
    // Construction, copy, and move are protected: only derived classes can
    // use them. A derived rule can still be copied as itself, but outside
    // code cannot assign one rule to another through two PricingRule
    // references, which would copy only the base part (slicing).
    PricingRule() = default;
    PricingRule(const PricingRule&) = default;
    PricingRule& operator=(const PricingRule&) = default;
    PricingRule(PricingRule&&) = default;
    PricingRule& operator=(PricingRule&&) = default;
};

// Takes `percent` per cent off every price. `final` means no class can
// derive from PercentOff; `public PricingRule` makes it usable wherever a
// PricingRule is expected.
class PercentOff final : public PricingRule {
public:
    // Throws std::invalid_argument unless 0 <= percent <= 100, so a
    // PercentOff that exists always holds a sensible percentage.
    explicit PercentOff(int percent);
    // `override` asks the compiler to check that this really replaces the
    // base class's virtual price(); a typo in the signature becomes an error.
    int price(int base_cents) const override;  // rounds down

private:
    int percent_;
};

// The rule that changes nothing: every item costs its base price.
class NoDiscount final : public PricingRule {
public:
    int price(int base_cents) const override { return base_cents; }
};

// Chooses a rule from configuration text such as "none" or "percent-off:10".
// Throws std::invalid_argument for anything else, including a percentage
// outside 0..100. Returns a new rule that the caller owns: the return type
// std::unique_ptr<PricingRule> is the single owner of the object and deletes
// it when it goes away. The caller only sees "some PricingRule"; which class
// it is was decided by the text, while the program runs.
[[nodiscard]] std::unique_ptr<PricingRule> rule_from_config(std::string_view text);

// A checkout that adds up scanned prices using a rule chosen at run time.
// Invariant: rule_ is not null (except after being moved from).
class RuntimeCheckout {
public:
    // Both take a unique_ptr by value: the caller hands the rule over (with
    // std::move, or straight from rule_from_config), and the checkout owns it
    // from then on. `const PricingRule` means the checkout only ever calls
    // const functions such as price() on it. A unique_ptr<PricingRule>
    // converts to unique_ptr<const PricingRule> automatically.
    // Both throw std::invalid_argument if given a null pointer.
    explicit RuntimeCheckout(std::unique_ptr<const PricingRule> rule);
    void set_rule(std::unique_ptr<const PricingRule> rule);
    // Remembers one item's base price; the rule is applied later, by total().
    void scan(int base_cents) { items_.push_back(base_cents); }
    // Sum of rule_->price(item) over every scanned item, using the rule
    // held now: after set_rule, the same items are priced the new way.
    [[nodiscard]] int total() const;

private:
    std::unique_ptr<const PricingRule> rule_;  // owned; the object is a derived rule
    std::vector<int> items_;
};
// [/snippet:runtime]

// [snippet:concept]
// Any type with a const price(int) that returns int is a pricing rule.
// No base class is needed.
// Read it as: "a type Rule is PricingRuleLike if, given a const Rule called
// rule and an int called base_cents, this expression compiles and its type
// is exactly int". Nothing here runs; the compiler only checks it.
template <typename Rule>
concept PricingRuleLike = requires(const Rule& rule, int base_cents) {
    // { expression } -> constraint: the expression must be valid, and its
    // result type must satisfy std::same_as<int> (be int, not double or long).
    { rule.price(base_cents) } -> std::same_as<int>;
};
// [/snippet:concept]

// [snippet:function-template]
// Adds up the prices in base_cents after applying `rule` to each one.
// `template <PricingRuleLike Rule>` makes Rule a type parameter that must
// satisfy the concept. The compiler works out Rule from the second argument
// (total_price(prices, PercentOff(10)) gives Rule = PercentOff) and writes a
// separate copy of this function for each Rule type it is called with.
// Both arguments are const references: read, never copied or changed.
template <PricingRuleLike Rule>
[[nodiscard]] int total_price(const std::vector<int>& base_cents, const Rule& rule) {
    int sum = 0;
    // An ordinary, non-virtual call: in total_price<HalfPrice>, this is
    // exactly HalfPrice::price, so the compiler can inline it.
    for (const int base : base_cents) sum += rule.price(base);
    return sum;
}
// [/snippet:function-template]

// [snippet:class-template]
// A rule type with no base class and no virtual functions. It satisfies
// PricingRuleLike only because it has the right price() function.
// Integer division drops the fraction: 425 / 2 is 212, not 212.5.
struct HalfPrice {
    [[nodiscard]] int price(int base_cents) const { return base_cents / 2; }
};

// A checkout whose rule type is part of its own type: Checkout<HalfPrice>
// is a class the compiler generates from this template with Rule replaced
// by HalfPrice. Different Rule types give different, unrelated classes.
template <PricingRuleLike Rule>
class Checkout {
public:
    // Takes the rule by value and moves it into the member: the checkout
    // keeps its own copy, and std::move avoids copying it a second time.
    explicit Checkout(Rule rule) : rule_(std::move(rule)) {}
    void scan(int base_cents) { items_.push_back(base_cents); }
    // Reuses the function template above; Rule is deduced from rule_.
    [[nodiscard]] int total() const { return total_price(items_, rule_); }

private:
    Rule rule_;  // held by value: the type is known, so no pointer is needed
    std::vector<int> items_;
};
// [/snippet:class-template]

}  // namespace lld::templates
