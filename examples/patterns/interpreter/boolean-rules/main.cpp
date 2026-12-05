#include <iostream>
#include <string>
#include <vector>

#include "before.hpp"
#include "parser.hpp"
#include "rule_set.hpp"

namespace {

std::string join(const std::vector<std::string>& words, const char* separator) {
    std::string out;
    for (const std::string& w : words) {
        out += (out.empty() ? "" : separator) + w;
    }
    return out;
}

}  // namespace

int main() {
    const std::vector<rules::Names> orders{
        {"member", "express"},
        {"first_order", "heavy", "gift"},
        {"staff", "heavy", "express", "suspended"},
        {"first_order", "member", "suspended"},
    };

    // [snippet:before-usage]
    // Each row is {rule name, facts that must be true, facts that must be
    // false}. free_shipping ("member and not heavy, or staff") takes two
    // rows. gift_wrap ("member or staff", and "express or gift", and not
    // suspended) takes four: one per pair of choices, each repeating
    // "not suspended".
    const std::vector<before::Row> table{
        {"free_shipping", {"member"}, {"heavy"}},
        {"free_shipping", {"staff"}, {}},
        {"welcome_discount", {"first_order"}, {"suspended"}},
        {"gift_wrap", {"member", "express"}, {"suspended"}},
        {"gift_wrap", {"member", "gift"}, {"suspended"}},
        {"gift_wrap", {"staff", "express"}, {"suspended"}},
        {"gift_wrap", {"staff", "gift"}, {"suspended"}},
    };
    std::cout << "before: gift_wrap needs " << before::rows_for(table, "gift_wrap")
              << " rows in the table\n";
    // [/snippet:before-usage]

    // [snippet:usage]
    // The inner braces build the Names set of every fact a rule may use.
    rules::RuleSet promotions{
        {"member", "staff", "first_order", "express", "heavy", "gift", "suspended"}};
    // Each add parses the text into a tree once; the trees are reused below.
    promotions.add("free_shipping", "member and not heavy or staff");
    promotions.add("welcome_discount", "first_order and not suspended");
    promotions.add("gift_wrap", "(member or staff) and (express or gift) and not suspended");

    std::cout << "rules:\n";
    for (const std::string& line : promotions.descriptions()) {
        std::cout << "  " << line << '\n';
    }
    // For each order (its set of true facts, defined above this excerpt),
    // print its facts and the rules that match it. join (a small helper in
    // this file) glues strings together with a separator; the braces build
    // a temporary vector from the set, whose names come out sorted.
    for (const rules::Names& order : orders) {
        std::cout << join({order.begin(), order.end()}, ", ") << ": "
                  << join(promotions.matching(order), " ") << '\n';
    }

    // Three broken rules. Each add throws ParseError before anything is
    // added, so the rule set is unchanged; catch prints the reason, which
    // what() returns with the position.
    for (const char* bad : {"member and or staff", "vip or staff", "(member or staff"}) {
        try {
            promotions.add("broken", bad);
        } catch (const rules::ParseError& e) {
            std::cout << "refused \"" << bad << "\": " << e.what() << '\n';
        }
    }
    // [/snippet:usage]

    int agree = 0;
    for (const rules::Names& order : orders) {
        std::vector<std::string> from_table;
        for (const char* rule : {"free_shipping", "welcome_discount", "gift_wrap"}) {
            if (before::applies(table, rule, order)) {
                from_table.emplace_back(rule);
            }
        }
        agree += from_table == promotions.matching(order) ? 1 : 0;
    }
    std::cout << "the table and the rules agree on " << agree << " of " << orders.size()
              << " orders\n";
}
