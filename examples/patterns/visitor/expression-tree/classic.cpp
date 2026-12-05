#include "classic.hpp"

#include <sstream>
#include <stdexcept>
#include <utility>

namespace classic {

namespace {

ExprPtr require(ExprPtr e) {
    if (!e) {
        throw std::invalid_argument("an operand must not be null");
    }
    return e;
}

std::string format(double value) {
    std::ostringstream out;
    out << value;
    return out.str();
}

// [snippet:evaluator]
// Visitors cannot return a value from visit, so each keeps its result.
// The "evaluate" operation: works out the number an expression stands for.
// Input: the values of the variables, given once to the constructor.
// After a node has accepted it, result() is that node's value. Throws
// std::out_of_range if a variable in the tree has no value.
class Evaluator final : public Visitor {
public:
    // Keeps a reference to the caller's values, not a copy. That is safe
    // because an Evaluator only lives inside one call to evaluate().
    explicit Evaluator(const Variables& values) : values_{values} {}
    double result() const { return result_; }

    // One visit per kind of node; each one stores the value of that node.
    void visit(const Number& node) override { result_ = node.value(); }
    // at() looks the name up and throws std::out_of_range if it is not in
    // the map. (The [] operator cannot be used here: the map is const.)
    void visit(const Variable& node) override { result_ = values_.at(node.name()); }
    // of(child) evaluates a child and gives back its value, so these lines
    // read like the arithmetic they do.
    void visit(const Add& node) override { result_ = of(node.left()) + of(node.right()); }
    void visit(const Multiply& node) override {
        result_ = of(node.left()) * of(node.right());
    }
    void visit(const Negate& node) override { result_ = -of(node.operand()); }

private:
    // "Evaluate this sub-tree": the child accepts this same evaluator,
    // which runs the right visit and leaves the child's value in result_.
    // Returning it straight away hands back a copy before the next call
    // overwrites result_.
    double of(const Expr& e) {
        e.accept(*this);
        return result_;
    }

    const Variables& values_;
    double result_ = 0.0;
};
// [/snippet:evaluator]

class Printer final : public Visitor {
public:
    const std::string& text() const { return text_; }

    void visit(const Number& node) override { text_ += format(node.value()); }
    void visit(const Variable& node) override { text_ += node.name(); }
    void visit(const Add& node) override { binary(node.left(), " + ", node.right()); }
    void visit(const Multiply& node) override { binary(node.left(), " * ", node.right()); }
    void visit(const Negate& node) override {
        text_ += '-';
        node.operand().accept(*this);
    }

private:
    void binary(const Expr& left, const char* op, const Expr& right) {
        text_ += '(';
        left.accept(*this);
        text_ += op;
        right.accept(*this);
        text_ += ')';
    }

    std::string text_;
};

// [snippet:collector]
// The "which variables are used?" operation. It walks the whole tree and
// adds each variable's name to one set, which keeps every name once, in
// sorted order. After the walk, take() hands the set over.
class VariableCollector final : public Visitor {
public:
    // Moves the set out instead of copying it. The collector's own set is
    // left in a valid but unspecified state, so call take() once, at the end.
    Names take() { return std::move(names_); }

    // A number has no variables. The parameter has no name because it is
    // not used, but the function must still exist: Visitor requires it.
    void visit(const Number&) override {}
    void visit(const Variable& node) override { names_.insert(node.name()); }
    // For a node with children, visit each child with this same collector,
    // so all the names end up in the one set.
    void visit(const Add& node) override {
        node.left().accept(*this);
        node.right().accept(*this);
    }
    void visit(const Multiply& node) override {
        node.left().accept(*this);
        node.right().accept(*this);
    }
    // Leaving this out would not compile: VariableCollector would still be
    // abstract. That is how this version cannot miss Negate.
    void visit(const Negate& node) override { node.operand().accept(*this); }

private:
    Names names_;
};
// [/snippet:collector]

}  // namespace

Variable::Variable(std::string name) : name_{std::move(name)} {
    if (name_.empty()) {
        throw std::invalid_argument("a variable needs a name");
    }
}

Add::Add(ExprPtr left, ExprPtr right)
    : left_{require(std::move(left))}, right_{require(std::move(right))} {}

Multiply::Multiply(ExprPtr left, ExprPtr right)
    : left_{require(std::move(left))}, right_{require(std::move(right))} {}

Negate::Negate(ExprPtr operand) : operand_{require(std::move(operand))} {}

ExprPtr number(double value) { return std::make_unique<Number>(value); }
ExprPtr variable(std::string name) { return std::make_unique<Variable>(std::move(name)); }
ExprPtr add(ExprPtr left, ExprPtr right) {
    return std::make_unique<Add>(std::move(left), std::move(right));
}
ExprPtr multiply(ExprPtr left, ExprPtr right) {
    return std::make_unique<Multiply>(std::move(left), std::move(right));
}
ExprPtr negate(ExprPtr operand) { return std::make_unique<Negate>(std::move(operand)); }

// [snippet:operations-impl]
// The three public functions all follow the same three steps: make the
// visitor on the stack, let the root node accept it (which walks the whole
// tree), then read the result. The visitor is destroyed when the function
// returns; the tree is only borrowed through `e` and is not changed.
double evaluate(const Expr& e, const Variables& values) {
    Evaluator evaluator{values};
    e.accept(evaluator);
    return evaluator.result();
}

std::string describe(const Expr& e) {
    Printer printer;
    e.accept(printer);
    return printer.text();
}

// take() moves the set out of the collector, so it is not copied.
Names variables(const Expr& e) {
    VariableCollector collector;
    e.accept(collector);
    return collector.take();
}
// [/snippet:operations-impl]

}  // namespace classic
