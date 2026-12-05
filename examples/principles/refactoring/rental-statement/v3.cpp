#include "v3.hpp"

#include <algorithm>
#include <cstdio>
#include <stdexcept>

namespace v3 {

namespace {
std::string describe(const Hire& hire) {
    return hire.tool.name + " (" + std::string{category_name(hire.tool.category)} + "), " +
           std::to_string(hire.days) + (hire.days == 1 ? " day" : " days");
}
}  // namespace

long long hire_cents(const Hire& hire) {
    if (hire.days < 1) {
        throw std::invalid_argument{hire.tool.name + ": a hire lasts at least 1 day"};
    }
    // Heavy equipment is charged for at least two days.
    int days = hire.tool.category == Category::heavy ? std::max(hire.days, 2) : hire.days;
    days = days / 7 * 5 + days % 7;  // a full week costs five days
    return days * hire.tool.daily_rate_cents;
}

long long deposit_cents(const Hire& hire) {
    return hire.tool.category == Category::power ? 5000 : 0;  // refundable
}

std::string money(long long cents) {
    char text[32];
    std::snprintf(text, sizeof text, "%lld.%02lld", cents / 100, cents % 100);
    return text;
}

std::string_view category_name(Category category) {
    switch (category) {
        case Category::hand:
            return "hand";
        case Category::power:
            return "power";
        case Category::heavy:
            return "heavy";
    }
    return "unknown";
}

// [snippet:split-impl]
// The first job: the numbers. No text formatting of money happens here.
Statement build_statement(const Customer& customer) {
    // Fields in the order Statement declares them: a copy of the name, no
    // lines yet ({} is an empty vector), and both totals at 0.
    Statement result{customer.name, {}, 0, 0};
    for (const Hire& hire : customer.hires) {
        // Throws for a bad hire, so no Statement is returned at all.
        const long long amount = hire_cents(hire);
        // {describe(hire), amount} builds a temporary StatementLine, which
        // push_back moves into the vector. describe is a private helper
        // in this file that gives text such as "drill (power), 3 days".
        result.lines.push_back({describe(hire), amount});
        result.hire_total_cents += amount;
        result.deposit_total_cents += deposit_cents(hire);
    }
    return result;
}

// The second job: the words. Only reads the Statement, and uses money()
// for every amount, so the format still lives in one place.
std::string format_text(const Statement& statement) {
    std::string text = "Hire statement for " + statement.customer + "\n";
    for (const StatementLine& line : statement.lines) {
        text += "  " + line.description + ": " + money(line.amount_cents) + "\n";
    }
    text += "Hire total: " + money(statement.hire_total_cents) + "\n";
    text += "Deposits (refundable): " + money(statement.deposit_total_cents) + "\n";
    text += "Amount due: " +
            money(statement.hire_total_cents + statement.deposit_total_cents) + "\n";
    return text;
}

// The old name and output, kept for every existing caller. The Statement
// returned by build_statement is a temporary: it lives until format_text
// has finished with it, then it is destroyed.
std::string statement(const Customer& customer) {
    return format_text(build_statement(customer));
}
// [/snippet:split-impl]

// [snippet:quote-impl]
std::string quote(const Tool& tool, int days) {
    // Build the hire that would happen (a copy of the tool), and ask the
    // same functions a statement asks.
    const Hire hire{tool, days};
    // hire_cents throws here for days < 1, before anything is returned.
    std::string text = describe(hire) + ": " + money(hire_cents(hire));
    // An if with an initializer: `deposit` is created, then tested, and
    // exists only inside this if. The deposit is mentioned only when there
    // is one.
    if (const long long deposit = deposit_cents(hire); deposit > 0) {
        text += " plus " + money(deposit) + " refundable deposit";
    }
    return text;
}
// [/snippet:quote-impl]

}  // namespace v3
