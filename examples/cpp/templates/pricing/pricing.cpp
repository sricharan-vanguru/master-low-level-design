// CPP-13 example: the runtime form's out-of-line functions.
//
// Ownership and thread safety: see pricing.hpp.
#include "pricing.hpp"

#include <charconv>
#include <stdexcept>
#include <utility>

namespace lld::templates {

// [snippet:runtime-impl]
// Stores the percentage, then refuses a bad one. Throwing from a constructor
// means the object never comes into existence, so no PercentOff can hold
// 150 or -5.
PercentOff::PercentOff(int percent) : percent_(percent) {
    if (percent < 0 || percent > 100) throw std::invalid_argument("percent must be 0 to 100");
}

// Multiply first, then divide, all in whole numbers: 10% off 850 is
// 850 * 90 / 100 = 76500 / 100 = 765. Dividing last keeps the result exact
// until the final step, which drops any fraction of a cent (rounds down).
int PercentOff::price(int base_cents) const { return base_cents * (100 - percent_) / 100; }

// Turns configuration text into a rule object. See the walkthrough below.
std::unique_ptr<PricingRule> rule_from_config(std::string_view text) {
    // std::make_unique<NoDiscount>() creates a NoDiscount on the heap and
    // returns its owner; it converts to the unique_ptr<PricingRule> returned.
    if (text == "none") return std::make_unique<NoDiscount>();
    constexpr std::string_view prefix = "percent-off:";
    // Does the text start with the prefix? substr(0, n) is the first n
    // characters (or fewer, if the text is shorter, which then cannot match).
    if (text.substr(0, prefix.size()) == prefix) {
        // Everything after the prefix: "10" for "percent-off:10". A
        // string_view is a window onto the same characters; nothing is copied.
        const std::string_view number = text.substr(prefix.size());
        int percent = 0;
        // std::from_chars reads an int from the characters between the two
        // pointers (start, one past the end). It returns two things, unpacked
        // here by a structured binding: `end`, where it stopped reading, and
        // `error`, a std::errc that is std::errc{} (no error) on success. It
        // never throws.
        const auto [end, error] = std::from_chars(number.data(), number.data() + number.size(), percent);
        // Accept only if a number was read AND it used every character:
        // "20x" reads 20 but stops before the "x", so `end` is not the end.
        if (error == std::errc{} && end == number.data() + number.size()) {
            // PercentOff's constructor still checks the range: "percent-off:120"
            // gets this far and then throws std::invalid_argument there.
            return std::make_unique<PercentOff>(percent);
        }
    }
    // Every text that did not return above ends here.
    throw std::invalid_argument("unknown pricing rule");
}

// The constructor reuses set_rule, so the null check is written once.
// std::move hands the pointer on: a unique_ptr cannot be copied.
RuntimeCheckout::RuntimeCheckout(std::unique_ptr<const PricingRule> rule) {
    set_rule(std::move(rule));
}

// Check first, then change: a null rule throws before rule_ is touched, so
// the checkout keeps its old rule. Assigning a new owner to rule_ deletes the
// rule it held before.
void RuntimeCheckout::set_rule(std::unique_ptr<const PricingRule> rule) {
    if (rule == nullptr) throw std::invalid_argument("a checkout needs a pricing rule");
    rule_ = std::move(rule);
}

// `rule_->price(base)` is a virtual call: the program looks up, while it
// runs, which class rule_ really points at, and calls that class's price.
int RuntimeCheckout::total() const {
    int sum = 0;
    for (const int base : items_) sum += rule_->price(base);  // virtual call
    return sum;
}
// [/snippet:runtime-impl]

}  // namespace lld::templates
