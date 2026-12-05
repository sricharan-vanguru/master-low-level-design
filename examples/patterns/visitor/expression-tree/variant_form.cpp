#include "variant_form.hpp"

#include <sstream>
#include <stdexcept>
#include <utility>

namespace alt {

namespace {

// [snippet:overloaded]
// Combines several lambdas into one object with an overloaded operator().
// `class... Fs` is a template parameter pack: any number of types, here
// the types of the lambdas passed in. Each lambda has its own unnamed
// type with one operator(), the code that runs when it is called.
// `: Fs...` makes overloaded inherit from every one of those types.
template <class... Fs>
struct overloaded : Fs... {
    // Brings every base's operator() into this struct, so they form one
    // overload set: calling the object with a Number picks the lambda
    // that takes a Number, and so on.
    using Fs::operator()...;
};
// A deduction guide: when you write overloaded{lambda1, lambda2, ...}, the
// compiler works out Fs from the lambdas, since nobody can name their types.
template <class... Fs>
overloaded(Fs...) -> overloaded<Fs...>;
// [/snippet:overloaded]

NodePtr make(auto kind) { return std::make_unique<const Node>(Node{std::move(kind)}); }

NodePtr require(NodePtr n) {
    if (!n) {
        throw std::invalid_argument("an operand must not be null");
    }
    return n;
}

}  // namespace

NodePtr number(double value) { return make(Number{value}); }
NodePtr variable(std::string name) {
    if (name.empty()) {
        throw std::invalid_argument("a variable needs a name");
    }
    return make(Variable{std::move(name)});
}
NodePtr add(NodePtr left, NodePtr right) {
    return make(Add{require(std::move(left)), require(std::move(right))});
}
NodePtr multiply(NodePtr left, NodePtr right) {
    return make(Multiply{require(std::move(left)), require(std::move(right))});
}
NodePtr negate(NodePtr operand) { return make(Negate{require(std::move(operand))}); }

// [snippet:variant-ops]
// The value of the expression under `n`. Same result as classic::evaluate,
// and it throws std::out_of_range in the same case: a variable with no
// value.
// `std::visit(callable, n.kind)` looks at which type the variant holds right
// now and calls the matching lambda with it. Each lambda handles one kind
// of node and returns that node's value, calling evaluate again on the
// children (`*x.left` follows the unique_ptr to the child Node).
// [&] lets a lambda use `values` by reference, without copying the map.
// The Number lambda needs nothing from outside, so its [] captures nothing.
// Every lambda returns a double, as std::visit requires: one result type.
double evaluate(const Node& n, const Variables& values) {
    return std::visit(
        overloaded{
            [](const Number& x) { return x.value; },
            [&](const Variable& x) { return values.at(x.name); },
            [&](const Add& x) { return evaluate(*x.left, values) + evaluate(*x.right, values); },
            [&](const Multiply& x) {
                return evaluate(*x.left, values) * evaluate(*x.right, values);
            },
            [&](const Negate& x) { return -evaluate(*x.operand, values); },
        },
        n.kind);
}

// The names of the variables under `n`, each once, sorted. Here the
// lambdas return nothing; instead they add to the local set `names`,
// which [&] lets them change. For a node with children, each recursive
// call returns a new set, and merge moves its names into `names`.
Names variables(const Node& n) {
    Names names;
    std::visit(overloaded{
                   [](const Number&) {},
                   [&](const Variable& x) { names.insert(x.name); },
                   [&](const Add& x) {
                       names.merge(variables(*x.left));
                       names.merge(variables(*x.right));
                   },
                   [&](const Multiply& x) {
                       names.merge(variables(*x.left));
                       names.merge(variables(*x.right));
                   },
                   [&](const Negate& x) { names.merge(variables(*x.operand)); },
               },
               n.kind);
    return names;
}
// [/snippet:variant-ops]

std::string describe(const Node& n) {
    return std::visit(
        overloaded{
            [](const Number& x) {
                std::ostringstream out;
                out << x.value;
                return out.str();
            },
            [](const Variable& x) { return x.name; },
            [](const Add& x) { return "(" + describe(*x.left) + " + " + describe(*x.right) + ")"; },
            [](const Multiply& x) {
                return "(" + describe(*x.left) + " * " + describe(*x.right) + ")";
            },
            [](const Negate& x) { return "-" + describe(*x.operand); },
        },
        n.kind);
}

}  // namespace alt
