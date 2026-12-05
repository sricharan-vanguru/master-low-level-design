#pragma once

#include <memory>
#include <string>

#include "variables.hpp"

namespace classic {

// [snippet:visitor]
// Forward declarations: "these classes exist and are defined later". That
// is enough for Visitor to take them by reference below, before the node
// classes themselves are written.
class Number;
class Variable;
class Add;
class Multiply;
class Negate;

// One visit function per kind of node. An operation on the tree is a
// class that derives from Visitor.
// All five functions are called visit; the compiler picks one by the type
// of the argument. Each is pure virtual (`= 0`), so an operation that
// leaves one out is still abstract and cannot be created: adding a sixth
// kind of node here makes every operation fail to compile until it handles
// the new kind.
class Visitor {
public:
    virtual ~Visitor() = default;
    virtual void visit(const Number& node) = 0;
    virtual void visit(const Variable& node) = 0;
    virtual void visit(const Add& node) = 0;
    virtual void visit(const Multiply& node) = 0;
    virtual void visit(const Negate& node) = 0;

protected:
    // Protected so that only derived visitors can be built or copied, and
    // copying through a Visitor& (which would copy only the base part) does
    // not compile.
    Visitor() = default;
    Visitor(const Visitor&) = default;
    Visitor& operator=(const Visitor&) = default;
};

// The base of every node. Nodes cannot be copied (`= delete`); a tree is
// owned through unique_ptrs, parent to child.
class Expr {
public:
    virtual ~Expr() = default;
    Expr(const Expr&) = delete;
    Expr& operator=(const Expr&) = delete;

    // Calls the visit function for this node's own type.
    // This is the only operation a node has. The node is const (it is not
    // changed) but the visitor is not, because a visitor builds up its
    // result as it goes.
    virtual void accept(Visitor& visitor) const = 0;

protected:
    Expr() = default;
};

// An owning pointer to a node that cannot be changed. Destroying the root
// pointer frees the whole tree.
using ExprPtr = std::unique_ptr<const Expr>;
// [/snippet:visitor]

// [snippet:nodes]
// A literal number, such as 2.
class Number final : public Expr {
public:
    explicit Number(double value) : value_{value} {}
    double value() const { return value_; }
    // Inside Number, *this is a `const Number&`, so the compiler picks
    // visit(const Number&). The call is virtual on the visitor, so it runs
    // that operation's version: Evaluator's, Printer's, and so on.
    void accept(Visitor& visitor) const override { visitor.visit(*this); }

private:
    double value_;
};

// A named variable, such as `x`.
class Variable final : public Expr {
public:
    // Throws std::invalid_argument if the name is empty.
    explicit Variable(std::string name);
    const std::string& name() const { return name_; }
    void accept(Visitor& visitor) const override { visitor.visit(*this); }

private:
    std::string name_;
};

// left + right. Owns both children.
class Add final : public Expr {
public:
    // Takes ownership of both children. Throws std::invalid_argument if
    // either one is null, so left() and right() can always follow the pointer.
    Add(ExprPtr left, ExprPtr right);
    const Expr& left() const { return *left_; }
    const Expr& right() const { return *right_; }
    void accept(Visitor& visitor) const override { visitor.visit(*this); }

private:
    ExprPtr left_;
    ExprPtr right_;
};
// [/snippet:nodes]

class Multiply final : public Expr {
public:
    Multiply(ExprPtr left, ExprPtr right);
    const Expr& left() const { return *left_; }
    const Expr& right() const { return *right_; }
    void accept(Visitor& visitor) const override { visitor.visit(*this); }

private:
    ExprPtr left_;
    ExprPtr right_;
};

class Negate final : public Expr {
public:
    explicit Negate(ExprPtr operand);
    const Expr& operand() const { return *operand_; }
    void accept(Visitor& visitor) const override { visitor.visit(*this); }

private:
    ExprPtr operand_;
};

// Building trees.
ExprPtr number(double value);
ExprPtr variable(std::string name);
ExprPtr add(ExprPtr left, ExprPtr right);
ExprPtr multiply(ExprPtr left, ExprPtr right);
ExprPtr negate(ExprPtr operand);

// [snippet:operations]
// The operations. Each is a visitor, hidden in classic.cpp.
// [[nodiscard]]: the compiler warns if a caller ignores the result.
// evaluate: the value, using `values` for the variables. Throws
// std::out_of_range if a variable has no value.
[[nodiscard]] double evaluate(const Expr& e, const Variables& values);
// describe: the formula as text, with brackets around every + and *,
// for example "((x + 2) * -y)".
[[nodiscard]] std::string describe(const Expr& e);
// variables: the names used in the formula, each once, sorted.
[[nodiscard]] Names variables(const Expr& e);
// [/snippet:operations]

}  // namespace classic
