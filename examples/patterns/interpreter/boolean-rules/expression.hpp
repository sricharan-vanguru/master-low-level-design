#pragma once

#include <memory>
#include <set>
#include <string>

namespace rules {

// [snippet:expression]
// A set of fact names. For one order, it holds the facts that are true;
// every other known fact is false.
// `using` gives the type a short name. std::set keeps the names sorted
// with no duplicates. std::less<> (with empty brackets) lets the set
// compare a stored std::string with a std::string_view directly, so
// contains(word) can look up a piece of text without first copying it
// into a new std::string.
using Names = std::set<std::string, std::less<>>;

// One node of a rule's tree. A rule is evaluated by asking its root.
// It is the interface every node type implements: a fact, a not, an and,
// or an or. Each node answers two questions about itself: is it true for
// this order (evaluate), and how is it written (describe).
class Expression {
public:
    // Virtual, so that deleting a node through an ExpressionPtr (a pointer
    // to the base class) runs the right derived destructor too.
    virtual ~Expression() = default;
    // No copying: nodes live in a tree and are handled through pointers.
    // A copy through the base class would slice off the derived part.
    Expression(const Expression&) = delete;
    Expression& operator=(const Expression&) = delete;

    // `= 0` makes these pure virtual: Expression has no body for them, and
    // each node class must supply its own. The facts that are true for one
    // order come in as a parameter, so the same tree can answer for many
    // orders. Both are const: evaluating or describing changes nothing.
    [[nodiscard]] virtual bool evaluate(const Names& true_facts) const = 0;
    [[nodiscard]] virtual std::string describe() const = 0;

protected:
    // Protected: only the node classes deriving from Expression can call
    // it, so nobody creates a bare Expression.
    Expression() = default;
};

// The owning pointer to a node. unique_ptr: exactly one owner, and the
// node is deleted when its owner goes away. Deleting a parent therefore
// deletes its whole subtree. `const Expression`: once built, a node
// cannot be changed through this pointer.
using ExpressionPtr = std::unique_ptr<const Expression>;
// [/snippet:expression]

// [snippet:nodes]
// The four node types, one per piece of the rule language. `final` means
// no class may derive from them. A Fact is a leaf: it holds a name and no
// children. Not owns one child; And and Or own two. Each child is an
// ExpressionPtr, so a parent owns its children outright.
class Fact final : public Expression {
public:
    explicit Fact(std::string name);
    bool evaluate(const Names& true_facts) const override;
    std::string describe() const override;

private:
    std::string name_;
};

// "not X": true when X is false.
class Not final : public Expression {
public:
    explicit Not(ExpressionPtr operand);
    bool evaluate(const Names& true_facts) const override;
    std::string describe() const override;

private:
    ExpressionPtr operand_;
};

// "left and right": true when both are. Or below is the same shape.
class And final : public Expression {
public:
    And(ExpressionPtr left, ExpressionPtr right);
    bool evaluate(const Names& true_facts) const override;
    std::string describe() const override;

private:
    ExpressionPtr left_;
    ExpressionPtr right_;
};

class Or final : public Expression {
public:
    Or(ExpressionPtr left, ExpressionPtr right);
    bool evaluate(const Names& true_facts) const override;
    std::string describe() const override;

private:
    ExpressionPtr left_;
    ExpressionPtr right_;
};
// [/snippet:nodes]

}  // namespace rules
