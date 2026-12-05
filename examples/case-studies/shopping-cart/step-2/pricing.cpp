#include "pricing.hpp"

#include <algorithm>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <variant>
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
Pricer::Pricer(const Catalog& catalog, std::vector<std::unique_ptr<Promotion>> promotions, const CouponBook& coupons)
    : catalog_(&catalog), promotions_(std::move(promotions)), coupons_(&coupons) {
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
    quote.after_promotions = so_far;
    quote.total = so_far;
    return quote;
}
// [/snippet:quote-impl]

Quote Pricer::quote(const Cart& cart, const CustomerId& customer, const std::vector<std::string>& codes) const {
    Quote quote = this->quote(cart);  // the promotions first, always
    apply_coupons(quote, customer, codes);
    return quote;
}

// [snippet:apply-coupons]
// The coupon rules, in two passes over the codes entered.
// Pass 1, in the order entered, decides which coupons are accepted. Each
// code is checked against the rules for one coupon (known, not entered
// twice, free for this customer, not refused with promotions, minimum
// spend met), then against the stacking rules (one percentage coupon at
// most, max_coupons in all). The first coupons to pass are kept; a later
// one that would break a stacking rule is refused, even if it is worth
// more (choosing the best set for the customer is a different rule).
// Pass 2 applies the accepted coupons in the fixed order: the percentage
// coupon first, then the amount coupons in the order entered, each on what
// is left. A coupon that would take off nothing is refused there, so that
// it is not used up for nothing; its place is not given to a coupon that
// pass 1 refused. So quote.rejected lists the pass 1 refusals in the order
// entered, then any pass 2 refusals.
void Pricer::apply_coupons(Quote& quote, const CustomerId& customer, const std::vector<std::string>& codes) const {
    const bool any_promotion = !quote.discounts.empty();
    // A coupon accepted in pass 1, and the code as typed, for a refusal in
    // pass 2. The pointer is to the book's coupon, which outlives this call.
    struct Accepted {
        std::string entered;
        const Coupon* coupon = nullptr;
    };
    std::optional<Accepted> percentage;  // the one percentage coupon accepted, if any
    std::vector<Accepted> amounts;       // the amount coupons accepted, in the order entered
    std::set<std::string> seen;          // normalised codes already in this request

    // A lambda that records a refusal; [&] lets it add to quote.rejected.
    auto refuse = [&](const std::string& entered, CouponRefusal reason, std::string text) {
        quote.rejected.push_back({entered, reason, std::move(text)});
    };

    // ---- pass 1: accept or refuse each code ----
    for (const std::string& entered : codes) {
        const std::string code = normalise_code(entered);
        const Coupon* coupon = coupons_->find(code);
        if (coupon == nullptr) {
            refuse(entered, CouponRefusal::unknown_code, "There is no coupon " + code + ".");
            continue;  // continue: on to the next code; this one is done
        }
        // insert returns a pair; .second is false when the code was there already.
        if (!seen.insert(code).second) {
            refuse(entered, CouponRefusal::entered_twice, code + " is already entered.");
            continue;
        }
        const CouponUse use = coupons_->use(code, customer);
        if (use == CouponUse::used) {
            refuse(entered, CouponRefusal::already_used, "You have already used " + code + ".");
            continue;
        }
        if (use == CouponUse::held) {
            refuse(entered, CouponRefusal::held_by_another_order,
                   code + " is held by your order that is waiting for payment.");
            continue;
        }
        if (coupon->not_with_promotions && any_promotion) {
            refuse(entered, CouponRefusal::not_with_promotions, code + " cannot be used with a promotion.");
            continue;
        }
        if (quote.after_promotions < coupon->minimum_spend) {  // exactly the minimum is enough
            refuse(entered, CouponRefusal::minimum_spend_not_met,
                   code + " needs a spend of " + to_string(coupon->minimum_spend) +
                       " after promotions; this order is " + to_string(quote.after_promotions) + ".");
            continue;
        }
        const bool is_percentage = std::holds_alternative<PercentOff>(coupon->value);
        if (is_percentage && percentage.has_value()) {
            refuse(entered, CouponRefusal::one_percentage_only, "Only one percentage coupon can be used per order.");
            continue;
        }
        // The count of coupons accepted so far: 1 if there is a percentage
        // coupon (the ?: gives 1 or 0), plus the amount coupons.
        const std::size_t accepted = (percentage.has_value() ? 1U : 0U) + amounts.size();
        if (accepted == max_coupons) {
            refuse(entered, CouponRefusal::too_many_coupons,
                   "At most " + std::to_string(max_coupons) + " coupons can be used per order.");
            continue;
        }
        if (is_percentage) {
            percentage = Accepted{entered, coupon};
        } else {
            amounts.push_back({entered, coupon});
        }
    }

    // ---- pass 2: apply them, the percentage coupon first ----
    Money so_far = quote.after_promotions;
    auto take = [&](const Accepted& accepted, Money amount) {
        const std::string& code = accepted.coupon->code;
        if (amount == Money{}) {
            refuse(accepted.entered, CouponRefusal::nothing_to_take_off, code + " would take nothing off this order.");
            return;  // leaves the lambda only, not apply_coupons
        }
        quote.coupons.push_back({code, amount});
        so_far = so_far - amount;
    };
    if (percentage.has_value()) {
        // percent_of rounds to the nearest cent, a half cent up. At most
        // 100 percent, so it never takes more than so_far. std::get is safe:
        // pass 1 put only a PercentOff coupon here.
        take(*percentage, percent_of(so_far, std::get<PercentOff>(percentage->coupon->value).percent));
    }
    for (const Accepted& accepted : amounts) {
        // std::min cuts the amount to what is left: the total never goes
        // below zero, and a 5.00 coupon on 3.00 takes 3.00.
        take(accepted, std::min(std::get<AmountOff>(accepted.coupon->value).amount, so_far));
    }
    quote.total = so_far;
}
// [/snippet:apply-coupons]

}  // namespace shop
