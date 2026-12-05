#include <memory>
#include <string>

#include "before.hpp"
#include "expression.hpp"
#include "lld_test.hpp"
#include "parser.hpp"

namespace {

// The facts the tests' rules may name.
const rules::Names known{"member", "staff", "heavy", "express", "gift"};

// Parse `text` and evaluate the tree at once for one set of true facts.
bool eval(const char* text, const rules::Names& true_facts) {
    return rules::parse(text, known)->evaluate(true_facts);
}

}  // namespace

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false. LLD_CHECK_EQ(actual, expected) does the same
// for actual == expected and also prints both values when they differ.
// They come from the site's small test header, lld_test.hpp.
//
// One "or" inside each of two groups already costs four rows. The two
// checks show the table working (staff + gift matches the last row) and
// a near miss (staff without express or gift matches none).
LLD_TEST(before_a_table_needs_a_row_for_every_combination) {
    // (member or staff) and (express or gift): 2 x 2 = 4 rows.
    const std::vector<before::Row> table{
        {"r", {"member", "express"}, {}},
        {"r", {"member", "gift"}, {}},
        {"r", {"staff", "express"}, {}},
        {"r", {"staff", "gift"}, {}},
    };
    LLD_CHECK(before::applies(table, "r", {"staff", "gift"}));
    LLD_CHECK(!before::applies(table, "r", {"staff", "member"}));
    // 4u is an unsigned 4, the same kind of number rows_for returns.
    LLD_CHECK_EQ(before::rows_for(table, "r"), 4u);
}
// [/snippet:before-tests]

// [snippet:tests]
// No parser: the tree for "member and not heavy" is built directly from
// nodes. Each make_unique creates a node and returns the ExpressionPtr
// that owns it; And takes ownership of both children. The order
// {"member"} is true, {"member", "heavy"} is not, and describe() shows
// the brackets the And node adds.
LLD_TEST(a_tree_built_by_hand_evaluates_like_the_text) {
    using namespace rules;  // lets the test write And, Fact, Not without rules::
    // member and not heavy
    const And rule{std::make_unique<Fact>("member"),
                   std::make_unique<Not>(std::make_unique<Fact>("heavy"))};
    LLD_CHECK(rule.evaluate({"member"}));
    LLD_CHECK(!rule.evaluate({"member", "heavy"}));
    LLD_CHECK_EQ(rule.describe(), std::string{"(member and not heavy)"});
}

// The describe() output shows how the parser grouped the text. With only
// "member" true, "member or (staff and heavy)" is true, but the version
// with explicit brackets, "(member or staff) and heavy", is false, so the
// grouping really changes the answer. eval is a small helper at the top
// of the test file: it parses the text and evaluates the tree at once.
LLD_TEST(and_binds_tighter_than_or_and_not_tightest) {
    LLD_CHECK_EQ(rules::parse("member or staff and heavy", known)->describe(),
                 std::string{"(member or (staff and heavy))"});
    LLD_CHECK_EQ(rules::parse("not member and staff", known)->describe(),
                 std::string{"(not member and staff)"});
    LLD_CHECK(eval("member or staff and heavy", {"member"}));
    LLD_CHECK(!eval("(member or staff) and heavy", {"member"}));
}

// "Round trip": describe a tree, parse that text again, and describe the
// new tree. The two descriptions must be identical, so the brackets that
// describe() adds mean exactly what the parser understood.
LLD_TEST(a_description_parses_back_to_the_same_tree) {
    const auto first = rules::parse("not (member or staff) and gift or express", known);
    const auto again = rules::parse(first->describe(), known);
    LLD_CHECK_EQ(again->describe(), first->describe());
}

// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// an exception of that type. In order: an unknown fact, empty text, an
// "and" with nothing after it, two facts with no operator between them,
// a missing ")", a keyword where a fact should be, and a capital letter
// (fact names are lowercase letters and _ only).
LLD_TEST(unknown_facts_and_bad_grammar_are_refused) {
    LLD_CHECK_THROWS(rules::parse("vip", known), rules::ParseError);
    LLD_CHECK_THROWS(rules::parse("", known), rules::ParseError);
    LLD_CHECK_THROWS(rules::parse("member and", known), rules::ParseError);
    LLD_CHECK_THROWS(rules::parse("member staff", known), rules::ParseError);
    LLD_CHECK_THROWS(rules::parse("(member", known), rules::ParseError);
    LLD_CHECK_THROWS(rules::parse("and", known), rules::ParseError);
    LLD_CHECK_THROWS(rules::parse("Member", known), rules::ParseError);
}

// The bad word, "or", starts at index 11 of "member and or staff" (count
// from 0: "member " is 0 to 6, "and " is 7 to 10). (void) discards the
// tree parse would return; LLD_CHECK(false) is reached, and fails the
// test, only if parse did not throw.
LLD_TEST(the_error_says_where) {
    try {
        (void)rules::parse("member and or staff", known);
        LLD_CHECK(false);
    } catch (const rules::ParseError& e) {
        LLD_CHECK_EQ(e.position(), 11u);
    }
}

// Each limit is tested just past it (refused) and just inside it
// (accepted). Each "not" and each "(" adds one level of nesting.
LLD_TEST(deep_nesting_and_long_rules_are_refused) {
    // 51 copies of "not " (max_depth is 50): one too many.
    std::string deep;
    for (int i = 0; i < rules::max_depth + 1; ++i) {
        deep += "not ";
    }
    LLD_CHECK_THROWS(rules::parse(deep + "member", known), rules::ParseError);
    // substr(4) drops the first four characters, one "not ", leaving 50.
    // An even number of nots cancels out, so the rule is true for member.
    LLD_CHECK(rules::parse(deep.substr(4) + "member", known)->evaluate({"member"}));  // 50 nots

    // std::string(count, ch) is `count` copies of one character: 51 "("s
    // and 51 ")"s, refused; then 50 of each, accepted.
    const std::string open(rules::max_depth + 1, '(');
    const std::string close(rules::max_depth + 1, ')');
    LLD_CHECK_THROWS(rules::parse(open + "member" + close, known), rules::ParseError);
    LLD_CHECK(rules::parse(open.substr(1) + "member" + close.substr(1), known)
                  ->evaluate({"member"}));


    // No nesting at all, only length: grow "member or member or ..." until
    // it is longer than max_length characters, which parse must refuse.
    std::string long_rule = "member";
    while (long_rule.size() <= rules::max_length) {
        long_rule += " or member";
    }
    LLD_CHECK_THROWS(rules::parse(long_rule, known), rules::ParseError);
}

// nullptr converts to an empty ExpressionPtr; the node constructors throw
// std::invalid_argument rather than build a tree with a hole in it.
LLD_TEST(null_operands_are_refused) {
    LLD_CHECK_THROWS(rules::Not{nullptr}, std::invalid_argument);
    LLD_CHECK_THROWS(rules::Or(std::make_unique<rules::Fact>("member"), nullptr),
                     std::invalid_argument);
}
// [/snippet:tests]
