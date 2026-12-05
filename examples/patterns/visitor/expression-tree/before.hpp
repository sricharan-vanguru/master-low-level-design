#pragma once

#include <memory>
#include <string>

#include "variables.hpp"

// [snippet:before]
namespace before {

// The base of every node in an expression tree such as `(x + 2) * -y`. It
// has no operations of its own: in this first design, each operation is a
// free function that asks a node which kind it is.
class Expr {
public:
    // Virtual, so deleting a node through an Expr pointer runs the right
    // destructor, which in turn frees that node's children. dynamic_cast
    // also needs the class to have at least one virtual function.
    virtual ~Expr() = default;
    // `= delete`: nodes cannot be copied. A tree is owned through
    // unique_ptrs, and a copy would have to decide what to do with them.
    Expr(const Expr&) = delete;
    Expr& operator=(const Expr&) = delete;

protected:
    // Only derived classes (the node kinds) can construct an Expr.
    Expr() = default;
};

// An owning pointer to a node that cannot be changed (`const Expr`). Each
// parent owns its children through these, so destroying the root frees the
// whole tree.
using ExprPtr = std::unique_ptr<const Expr>;

// A literal number, such as 2.
class Number final : public Expr {
public:
    explicit Number(double value) : value_{value} {}
    double value() const { return value_; }

private:
    double value_;
};

// A named variable, such as `x`; its value is looked up when evaluating.
class Variable final : public Expr {
public:
    // Takes the name by value and moves it into the member: one copy at most.
    explicit Variable(std::string name) : name_{std::move(name)} {}
    const std::string& name() const { return name_; }

private:
    std::string name_;
};

// left + right. Takes ownership of both children: std::move hands each
// unique_ptr over, and the caller's pointers are left empty.
class Add final : public Expr {
public:
    Add(ExprPtr left, ExprPtr right) : left_{std::move(left)}, right_{std::move(right)} {}
    // *left_ follows the pointer to the child node itself. Returns a
    // reference, so nothing is copied; it is valid while this Add lives.
    const Expr& left() const { return *left_; }
    const Expr& right() const { return *right_; }

private:
    ExprPtr left_, right_;
};

// left * right, owned the same way as Add.
class Multiply final : public Expr {
public:
    Multiply(ExprPtr left, ExprPtr right) : left_{std::move(left)}, right_{std::move(right)} {}
    const Expr& left() const { return *left_; }
    const Expr& right() const { return *right_; }

private:
    ExprPtr left_, right_;
};

// -operand. Added to the program after evaluate and variables were written.
class Negate final : public Expr {  // added later
public:
    explicit Negate(ExprPtr operand) : operand_{std::move(operand)} {}
    const Expr& operand() const { return *operand_; }

private:
    ExprPtr operand_;
};

// Each operation asks "which kind of node is this?" with dynamic_cast.
// When Negate was added, someone had to find and update every such
// function by hand. One was updated and one was missed, and the compiler
// could not warn about it: nothing links the list of node kinds to the list
// of cases in each function.
// evaluate: the value of the expression, using `values` for the
// variables. Throws std::out_of_range if a variable has no value.
double evaluate(const Expr& e, const Variables& values);  // updated for Negate
// variables: the names of the variables the expression uses, sorted.
Names variables(const Expr& e);                           // not updated
// [/snippet:before]

}  // namespace before
