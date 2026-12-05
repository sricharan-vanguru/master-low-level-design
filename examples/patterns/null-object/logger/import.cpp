#include "import.hpp"

#include <charconv>
#include <cstddef>
#include <optional>
#include <string_view>
#include <system_error>
#include <variant>

namespace {

constexpr int max_amount_cents = 10'000'000;  // keeps amount * 100 well inside int

struct ParsedLine {
    std::string_view customer_id;
    int amount_cents = 0;
};

// The parsed line, or the reason it does not parse.
std::variant<ParsedLine, std::string> parse_line(std::string_view line) {
    const std::size_t comma = line.find(',');
    if (comma == std::string_view::npos || comma == 0) {
        return std::string{"expected \"customer,amount_cents\""};
    }
    const std::string_view amount_text = line.substr(comma + 1);
    int amount = 0;
    const auto [end, error] = std::from_chars(amount_text.data(), amount_text.data() + amount_text.size(), amount);
    if (error != std::errc{} || end != amount_text.data() + amount_text.size() || amount <= 0 ||
        amount > max_amount_cents) {
        return "bad amount \"" + std::string{amount_text} + "\"";
    }
    return ParsedLine{line.substr(0, comma), amount};
}

std::string where(std::size_t index) { return "line " + std::to_string(index + 1) + ": "; }

int charge(int amount_cents, const Customer& customer) {
    return amount_cents * (100 - customer.discount_percent) / 100;
}

}  // namespace

// [snippet:import-impl]
// Reads the lines in order. Each line either becomes an Order or is
// skipped with a logged reason; there is no third outcome. Three helpers
// from earlier in this file do the small jobs: parse_line splits
// "customer,amount_cents" and checks the amount, where(i) builds the
// "line 2: " style prefix, and charge applies the discount, rounding down.
ImportResult import_orders(const std::vector<std::string>& lines, const CustomerDirectory& customers, Logger& log) {
    ImportResult result;
    // An index loop rather than a range-for, because the messages need the
    // line number. where(i) adds 1, so the first line is "line 1".
    for (std::size_t i = 0; i < lines.size(); ++i) {
        // parse_line returns a std::variant: it holds either a ParsedLine
        // (the line was good) or a std::string (why it was bad), never both.
        const std::variant<ParsedLine, std::string> parsed = parse_line(lines[i]);
        // std::get_if returns a pointer to the string if the variant holds
        // one, and nullptr otherwise. Declaring `why` inside the if means
        // the branch runs only for a bad line, and `why` exists only there.
        if (const std::string* why = std::get_if<std::string>(&parsed)) {
            log.log(where(i) + *why);  // no null check: log is a reference
            ++result.skipped;
            continue;  // go straight to the next line
        }
        // Past the if, the variant must hold a ParsedLine, so std::get
        // cannot throw here. `const ParsedLine&` reads it in place.
        const ParsedLine& line = std::get<ParsedLine>(parsed);
        const std::optional<Customer> customer = customers.find(line.customer_id);
        // An empty optional converts to false: the id is not in the directory.
        if (!customer) {
            log.log(where(i) + "unknown customer \"" + std::string{line.customer_id} + "\"");
            ++result.skipped;
            continue;
        }
        // Only now is it safe to use `customer->` and `*customer`: the check
        // above proved the optional holds a Customer.
        result.orders.push_back(Order{customer->id, charge(line.amount_cents, *customer)});
    }
    // One summary at the end, whether or not anything was skipped.
    log.log("imported " + std::to_string(result.orders.size()) + ", skipped " + std::to_string(result.skipped));
    return result;
}
// [/snippet:import-impl]

namespace before {

// [snippet:before-impl]
// The same import as the Null Object version (which takes Logger&), except
// that `log` is a pointer that may be nullptr. parse_line, where, and
// charge are small helpers earlier in this file: parse_line returns either
// the parsed line or a std::string saying why it is bad, where(i) builds
// "line 1: " and so on, and charge applies the discount.
ImportResult import_orders(const std::vector<std::string>& lines, const CustomerDirectory& customers, Logger* log) {
    ImportResult result;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::variant<ParsedLine, std::string> parsed = parse_line(lines[i]);
        // std::get_if gives a pointer to the reason if the line was bad,
        // or nullptr if it parsed, so this branch handles bad lines only.
        if (const std::string* why = std::get_if<std::string>(&parsed)) {
            // Check 1 of 3. `log->log(...)` through a null pointer would be
            // undefined behaviour, so every call must be guarded like this.
            if (log != nullptr) {
                log->log(where(i) + *why);
            }
            ++result.skipped;
            continue;
        }
        const ParsedLine& line = std::get<ParsedLine>(parsed);
        const std::optional<Customer> customer = customers.find(line.customer_id);
        if (!customer) {
            if (log != nullptr) {  // check 2 of 3: the same question again
                log->log(where(i) + "unknown customer \"" + std::string{line.customer_id} + "\"");
            }
            ++result.skipped;
            continue;
        }
        result.orders.push_back(Order{customer->id, charge(line.amount_cents, *customer)});
    }
    if (log != nullptr) {  // check 3 of 3, for the summary
        log->log("imported " + std::to_string(result.orders.size()) + ", skipped " + std::to_string(result.skipped));
    }
    return result;
}
// [/snippet:before-impl]

}  // namespace before

namespace flawed {

ImportResult import_orders(const std::vector<std::string>& lines, const CustomerDirectory& customers, Logger& log) {
    ImportResult result;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::variant<ParsedLine, std::string> parsed = parse_line(lines[i]);
        if (const std::string* why = std::get_if<std::string>(&parsed)) {
            log.log(where(i) + *why);
            ++result.skipped;
            continue;
        }
        const ParsedLine& line = std::get<ParsedLine>(parsed);
        // [snippet:flawed-use]
        // The flaw: find_or_unknown always returns a Customer, so there is
        // nothing to check. For an unknown id such as "bo" it returns the
        // made-up customer with id "" and 0 percent discount, and the line
        // below records an order for that empty id at the full amount. No
        // message is logged and `skipped` is not incremented.
        const Customer customer = find_or_unknown(customers, line.customer_id);
        result.orders.push_back(Order{customer.id, charge(line.amount_cents, customer)});  // never skipped
        // [/snippet:flawed-use]
    }
    log.log("imported " + std::to_string(result.orders.size()) + ", skipped " + std::to_string(result.skipped));
    return result;
}

}  // namespace flawed
