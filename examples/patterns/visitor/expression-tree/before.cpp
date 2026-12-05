#include "before.hpp"

#include <stdexcept>

namespace before {

double evaluate(const Expr& e, const Variables& values) {
    if (const auto* n = dynamic_cast<const Number*>(&e)) {
        return n->value();
    }
    if (const auto* v = dynamic_cast<const Variable*>(&e)) {
        return values.at(v->name());
    }
    if (const auto* a = dynamic_cast<const Add*>(&e)) {
        return evaluate(a->left(), values) + evaluate(a->right(), values);
    }
    if (const auto* m = dynamic_cast<const Multiply*>(&e)) {
        return evaluate(m->left(), values) * evaluate(m->right(), values);
    }
    if (const auto* n = dynamic_cast<const Negate*>(&e)) {
        return -evaluate(n->operand(), values);
    }
    throw std::logic_error("evaluate: unknown kind of node");
}

// [snippet:before-impl]
// Collects the names of the variables in the tree under `e`, by asking
// "is it this kind? is it that kind?" and calling itself on the children.
// This is the function that was never updated for Negate.
Names variables(const Expr& e) {
    Names names;
    // `dynamic_cast<const Variable*>(&e)` checks, while the program runs,
    // whether `e` really is a Variable. If it is, the result points to it
    // as a Variable; if not, the result is nullptr. Declaring `v` inside
    // the `if` tests that pointer: the branch runs only for a Variable.
    if (const auto* v = dynamic_cast<const Variable*>(&e)) {
        names.insert(v->name());
    } else if (const auto* a = dynamic_cast<const Add*>(&e)) {
        // Call variables on each child, then merge moves the names from
        // that returned set into `names`. A name already present is not
        // added twice: a std::set holds each value once.
        names.merge(variables(a->left()));
        names.merge(variables(a->right()));
    } else if (const auto* m = dynamic_cast<const Multiply*>(&e)) {
        names.merge(variables(m->left()));
        names.merge(variables(m->right()));
    }
    // A Number has no variables. So, by accident, has a Negate: this
    // function was written before Negate existed, and nothing said so.
    return names;
}
// [/snippet:before-impl]

}  // namespace before
