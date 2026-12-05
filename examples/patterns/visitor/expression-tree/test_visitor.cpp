#include <memory>
#include <stdexcept>
#include <string>

#include "before.hpp"
#include "classic.hpp"
#include "lld_test.hpp"
#include "variant_form.hpp"

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_EQ(actual, expected) fails
// unless the two are equal. They come from the site's small test header,
// lld_test.hpp.
// This test pins the bug, so that fixing it would be noticed: the tree
// `-y` uses the variable `y`, yet variables() returns an empty set. The
// {{"y", 4.0}} argument builds a Variables map with one entry, `y = 4`.
LLD_TEST(before_a_new_node_type_is_silently_skipped) {
    using namespace before;
    const Negate tree{std::make_unique<Variable>("y")};
    LLD_CHECK_EQ(before::evaluate(tree, {{"y", 4.0}}), -4.0);  // updated
    LLD_CHECK(before::variables(tree).empty());                // not updated: wrong
}
// [/snippet:before-tests]

// [snippet:tests]
// `(2 * x) + -y`, with `x = 5` and `y = 1.5`: 10 + -1.5 = 8.5. One tree with
// every kind of node, so each operation must handle all five. The value
// compares exactly because 8.5 and every step to it are exact in a double.
// The extra brackets in LLD_CHECK((...)) are needed because the comma in
// Names{"x", "y"} would otherwise split the macro's argument in two.
LLD_TEST(each_operation_visits_every_kind_of_node) {
    using namespace classic;
    const ExprPtr tree = add(multiply(number(2), variable("x")), negate(variable("y")));
    LLD_CHECK_EQ(evaluate(*tree, {{"x", 5.0}, {"y", 1.5}}), 8.5);
    LLD_CHECK_EQ(describe(*tree), std::string{"((2 * x) + -y)"});
    LLD_CHECK((variables(*tree) == Names{"x", "y"}));
}

// The formula `-(a + b * 0.5)` built in both forms, with `a = 2`, `b = -3`
// (value -0.5). Each operation must give the same answer in both.
LLD_TEST(the_classic_and_variant_forms_agree) {
    const Variables values{{"a", 2.0}, {"b", -3.0}};
    const auto c = classic::negate(classic::add(classic::variable("a"),
                                                classic::multiply(classic::variable("b"),
                                                                  classic::number(0.5))));
    const auto v = alt::negate(
        alt::add(alt::variable("a"), alt::multiply(alt::variable("b"), alt::number(0.5))));
    LLD_CHECK_EQ(classic::evaluate(*c, values), alt::evaluate(*v, values));
    LLD_CHECK_EQ(classic::describe(*c), alt::describe(*v));
    LLD_CHECK(classic::variables(*c) == alt::variables(*v));
}

// A variable with no value makes evaluate throw std::out_of_range, in both
// forms. `(void)` throws away the [[nodiscard]] result on purpose. A null
// child makes the builder throw std::invalid_argument; nullptr converts to
// an empty ExprPtr or NodePtr.
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type of exception.
LLD_TEST(a_missing_value_or_operand_is_refused) {
    LLD_CHECK_THROWS((void)classic::evaluate(*classic::variable("z"), {}), std::out_of_range);
    LLD_CHECK_THROWS((void)alt::evaluate(*alt::variable("z"), {}), std::out_of_range);
    LLD_CHECK_THROWS(classic::add(classic::number(1), nullptr), std::invalid_argument);
    LLD_CHECK_THROWS(alt::negate(nullptr), std::invalid_argument);
}

// The tree is built once and evaluated twice with different values: the
// operations only read it. `x * x` uses `x` twice, but the set lists it once.
LLD_TEST(one_tree_can_be_used_by_many_operations) {
    using namespace classic;
    const ExprPtr tree = multiply(variable("x"), variable("x"));
    LLD_CHECK_EQ(evaluate(*tree, {{"x", 3.0}}), 9.0);
    LLD_CHECK_EQ(evaluate(*tree, {{"x", -2.0}}), 4.0);
    LLD_CHECK(variables(*tree) == Names{"x"});
}
// [/snippet:tests]
