#include "expression.hpp"

#include <stdexcept>
#include <utility>

namespace rules {

namespace {

ExpressionPtr require(ExpressionPtr operand) {
    if (!operand) {
        throw std::invalid_argument("an operand must not be null");
    }
    return operand;
}

}  // namespace

// [snippet:nodes-impl]
// A fact is true for an order exactly when its name is in the order's set
// of true facts. The name is taken by value and moved into name_ (no second
// copy). Throws std::invalid_argument for an empty name.
Fact::Fact(std::string name) : name_{std::move(name)} {
    if (name_.empty()) {
        throw std::invalid_argument("a fact needs a name");
    }
}

bool Fact::evaluate(const Names& true_facts) const {
    return true_facts.contains(name_);
}

std::string Fact::describe() const { return name_; }

// `require` (a small helper earlier in this file) throws
// std::invalid_argument if the pointer is null, and otherwise hands it
// straight back. std::move passes ownership of the child along: a
// unique_ptr cannot be copied, only moved. So every Not that exists has a
// child, and Not now owns it.
Not::Not(ExpressionPtr operand) : operand_{require(std::move(operand))} {}

// Ask the child, then flip the answer. `->` calls through the pointer.
bool Not::evaluate(const Names& true_facts) const {
    return !operand_->evaluate(true_facts);
}

std::string Not::describe() const { return "not " + operand_->describe(); }

// Both children are required. If `right` is null, require throws after
// left_ was set; left_ is then destroyed, so its subtree is not leaked.
And::And(ExpressionPtr left, ExpressionPtr right)
    : left_{require(std::move(left))}, right_{require(std::move(right))} {}

// Recursion: each child evaluates its own subtree the same way. `&&`
// stops early: if the left side is false, the right side is never asked.
bool And::evaluate(const Names& true_facts) const {
    return left_->evaluate(true_facts) && right_->evaluate(true_facts);
}

// Brackets round every and, so the grouping is always visible.
std::string And::describe() const {
    return "(" + left_->describe() + " and " + right_->describe() + ")";
}

Or::Or(ExpressionPtr left, ExpressionPtr right)
    : left_{require(std::move(left))}, right_{require(std::move(right))} {}

// `||` stops early too: if the left side is true, the right is skipped.
bool Or::evaluate(const Names& true_facts) const {
    return left_->evaluate(true_facts) || right_->evaluate(true_facts);
}

std::string Or::describe() const {
    return "(" + left_->describe() + " or " + right_->describe() + ")";
}
// [/snippet:nodes-impl]

}  // namespace rules
