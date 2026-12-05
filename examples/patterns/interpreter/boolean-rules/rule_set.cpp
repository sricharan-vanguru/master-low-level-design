#include "rule_set.hpp"

#include <utility>

#include "parser.hpp"

namespace rules {

// [snippet:rule-set-impl]
// Parse first, change second: if parse throws, rules_ is untouched. Then
// the name and the tree are both moved into a new Rule at the end of
// rules_ (the tree cannot be copied, only moved).
void RuleSet::add(std::string name, std::string_view text) {
    ExpressionPtr condition = parse(text, known_);  // may throw; nothing added yet
    rules_.push_back(Rule{std::move(name), std::move(condition)});
}

// Ask each tree's root about this order; evaluate works down the tree.
// The names are copied into the result, so it does not depend on the
// RuleSet staying alive.
std::vector<std::string> RuleSet::matching(const Names& true_facts) const {
    std::vector<std::string> names;
    for (const Rule& rule : rules_) {
        if (rule.condition->evaluate(true_facts)) {
            names.push_back(rule.name);
        }
    }
    return names;
}
// [/snippet:rule-set-impl]

std::vector<std::string> RuleSet::descriptions() const {
    std::vector<std::string> lines;
    for (const Rule& rule : rules_) {
        lines.push_back(rule.name + " = " + rule.condition->describe());
    }
    return lines;
}

}  // namespace rules
