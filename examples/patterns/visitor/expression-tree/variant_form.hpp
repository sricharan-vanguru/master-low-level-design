#pragma once

#include <memory>
#include <string>
#include <variant>

#include "variables.hpp"

namespace alt {

// [snippet:variant-nodes]
// Node is only declared here and defined at the bottom, because the node
// kinds below need NodePtr, and Node in turn needs the node kinds. A
// std::unique_ptr may point to a type that is declared but not yet defined.
struct Node;
// An owning pointer to a node that cannot be changed.
using NodePtr = std::unique_ptr<const Node>;

// The kinds of node are plain structs: data only, no base class, no
// virtual functions, no accept. The operations live elsewhere.
struct Number {
    double value;
};
struct Variable {
    std::string name;
};
// Owns its two children.
struct Add {
    NodePtr left, right;
};
struct Multiply {
    NodePtr left, right;
};
struct Negate {
    NodePtr operand;
};

// A node is exactly one of these. The set of kinds is closed: it is
// written here, once.
// std::variant holds one value of one of the listed types at a time, and
// remembers which. So a Node holds a Number, or a Variable, or an Add, and
// so on. Adding a kind means adding it to this list, and then every
// std::visit that does not handle it stops compiling.
struct Node {
    std::variant<Number, Variable, Add, Multiply, Negate> kind;
};
// [/snippet:variant-nodes]

NodePtr number(double value);
NodePtr variable(std::string name);
NodePtr add(NodePtr left, NodePtr right);
NodePtr multiply(NodePtr left, NodePtr right);
NodePtr negate(NodePtr operand);

[[nodiscard]] double evaluate(const Node& n, const Variables& values);
[[nodiscard]] std::string describe(const Node& n);
[[nodiscard]] Names variables(const Node& n);

}  // namespace alt
