#pragma once

#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "expression.hpp"

namespace rules {

// [snippet:rule-set]
// Named rules over a fixed vocabulary of facts, as loaded from configuration.
// This is the pattern's client: it parses each rule once, keeps the tree,
// and asks every tree about each order. `known` is the list of fact names
// a rule may use.
class RuleSet {
public:
    explicit RuleSet(Names known) : known_{std::move(known)} {}
    // Copying is deleted (each tree has one owner); moving is allowed,
    // and hands the trees over to the new RuleSet.
    RuleSet(const RuleSet&) = delete;  // owns trees
    RuleSet& operator=(const RuleSet&) = delete;
    RuleSet(RuleSet&&) = default;
    RuleSet& operator=(RuleSet&&) = default;


    // Throws ParseError, and adds nothing, if `text` is not a valid rule.
    void add(std::string name, std::string_view text);

    // The names of the rules that are true for one order, in the order the
    // rules were added.
    [[nodiscard]] std::vector<std::string> matching(const Names& true_facts) const;
    // One "name = fully bracketed rule" line per rule, from describe().
    [[nodiscard]] std::vector<std::string> descriptions() const;

private:
    // One rule: its name and the root of its tree, which it owns.
    struct Rule {
        std::string name;
        ExpressionPtr condition;
    };

    Names known_;
    std::vector<Rule> rules_;
};
// [/snippet:rule-set]

}  // namespace rules
