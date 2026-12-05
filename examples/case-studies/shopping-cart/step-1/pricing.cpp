#include "pricing.hpp"

#include <stdexcept>
#include <utility>

namespace shop {

MultiBuy::MultiBuy(std::string label, Sku sku, int buy, int pay)
    : label_(std::move(label)), sku_(std::move(sku)), buy_(buy), pay_(pay) {
    if (pay_ < 1 || pay_ >= buy_) throw std::invalid_argument("a multi-buy needs 1 <= pay < buy");
}

// Finds the promotion's SKU among the lines (a cart has at most one line
// per SKU). quantity / buy_ is a whole-number division: the number of full
// groups, with the rest thrown away. Each group gets (buy_ - pay_) units
// free. 7 teas at 3 for 2: 7 / 3 = 2 groups, 2 * 1 = 2 teas free.
// The parameter name is in a comment because this rule does not use it,
// which keeps an "unused parameter" warning away.
Money MultiBuy::discount(const std::vector<PricedLine>& lines, Money /*so_far*/) const {
    for (const PricedLine& line : lines) {
        if (line.sku == sku_) return line.unit * ((line.quantity / buy_) * (buy_ - pay_));
    }
    // No line for the SKU: nothing off. `return {};` makes a Money of zero.
    return {};
}

SpendAndSave::SpendAndSave(std::string label, Money threshold, int percent)
    : label_(std::move(label)), threshold_(threshold), percent_(percent) {
    if (threshold_ < Money{} || percent_ < 1 || percent_ > 100) {
        throw std::invalid_argument("spend and save needs a threshold of at least 0 and a percent of 1 to 100");
    }
}

// Looks only at the total so far, which is why its place in the list of
// promotions matters: after the multi-buy, it measures the lower total.
Money SpendAndSave::discount(const std::vector<PricedLine>& /*lines*/, Money so_far) const {
    return so_far >= threshold_ ? percent_of(so_far, percent_) : Money{};
}

// [snippet:quote-impl]
Pricer::Pricer(const Catalog& catalog, std::vector<std::unique_ptr<Promotion>> promotions)
    : catalog_(&catalog), promotions_(std::move(promotions)) {
    for (const auto& promotion : promotions_) {
        if (!promotion) throw std::invalid_argument("a promotion cannot be null");
    }
}

// Two passes. First, each cart line is priced from the catalog, or listed
// as unavailable. Then each promotion, in order, takes its discount off
// what is left so far. The Pricer, not each promotion, enforces the two
// rules every promotion must keep: never negative, never below zero.
Quote Pricer::quote(const Cart& cart) const {
    Quote quote;
    for (const CartLine& line : cart.lines()) {
        // An if with a declaration: product lives only in this if and its
        // else, and the branch runs when it is not nullptr.
        if (const Product* product = catalog_->find(line.sku)) {
            quote.lines.push_back({line.sku, product->name, product->price, line.quantity});
            quote.subtotal = quote.subtotal + quote.lines.back().total();
        } else {
            quote.unavailable.push_back(line.sku);
        }
    }
    Money so_far = quote.subtotal;
    for (const auto& promotion : promotions_) {
        // A virtual call: it runs the rule of the promotion's own class.
        Money amount = promotion->discount(quote.lines, so_far);
        if (amount < Money{}) throw std::logic_error("a promotion returned a negative discount: " + promotion->label());
        if (amount > so_far) amount = so_far;  // a total never goes below zero
        if (amount == Money{}) continue;  // a promotion that did not apply is not listed
        quote.discounts.push_back({promotion->label(), amount});
        so_far = so_far - amount;
    }
    quote.total = so_far;
    return quote;
}
// [/snippet:quote-impl]

}  // namespace shop
