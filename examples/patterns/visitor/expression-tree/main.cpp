#include <iostream>
#include <memory>
#include <string>

#include "before.hpp"
#include "classic.hpp"
#include "variant_form.hpp"

namespace {

std::string join(const Names& names) {
    std::string out;
    for (const std::string& n : names) {
        out += (out.empty() ? "" : " ") + n;
    }
    return out;
}

}  // namespace

int main() {
    const Variables values{{"x", 3.0}, {"y", 4.0}};

    // [snippet:before-usage]
    // `values` (above, outside this snippet) gives `x = 3` and `y = 4`.
    // The braces make a scope, so `using namespace before` applies only
    // inside it, and the tree is destroyed at the closing brace.
    {
        using namespace before;
        // (x + 2) * -y
        // The root, a Multiply, is a local object; every node below it is
        // made with std::make_unique and owned by its parent. A
        // std::unique_ptr<Add> converts to the ExprPtr the constructor
        // takes. Number(2) receives the int 2 as the double 2.0.
        const Multiply tree{
            std::make_unique<Add>(std::make_unique<Variable>("x"), std::make_unique<Number>(2)),
            std::make_unique<Negate>(std::make_unique<Variable>("y"))};
        // join (top of this file) puts the names in one string with spaces.
        // evaluate knows about Negate and gives -20; variables does not,
        // so it never looks inside `-y` and reports only `x`.
        std::cout << "before: value " << evaluate(tree, values) << ", variables "
                  << join(variables(tree)) << '\n';
    }
    // [/snippet:before-usage]

    // [snippet:usage]
    // The same formula, `(x + 2) * -y`, in both forms, with `x = 3`, `y = 4`.
    {
        using namespace classic;
        // The builder functions each return an ExprPtr. Each result is a
        // temporary, so it is moved into the call around it: ownership
        // flows upward until `tree` owns the whole tree.
        const ExprPtr tree =
            multiply(add(variable("x"), number(2)), negate(variable("y")));
        // *tree is the root node itself, which the operations take by
        // reference. Three operations, one tree, no change to any node.
        std::cout << "classic: " << describe(*tree) << " = " << evaluate(*tree, values)
                  << ", variables " << join(variables(*tree)) << '\n';
    }
    // The variant form has builders with the same names, so the code that
    // builds and uses the tree reads exactly the same.
    {
        using namespace alt;
        const NodePtr tree =
            multiply(add(variable("x"), number(2)), negate(variable("y")));
        std::cout << "variant: " << describe(*tree) << " = " << evaluate(*tree, values)
                  << ", variables " << join(variables(*tree)) << '\n';
    }
    // [/snippet:usage]

    try {
        (void)classic::evaluate(*classic::variable("z"), values);
    } catch (const std::out_of_range&) {
        std::cout << "classic: z has no value\n";
    }
}
