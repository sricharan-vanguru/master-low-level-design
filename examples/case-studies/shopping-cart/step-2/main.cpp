// CS-08 step 2 demo: coupons. Two coupons stack and two are refused with
// reasons; a coupon stays held while a payment has no answer, and is used
// once it is paid; a declined card frees its coupon; a percentage rounds
// half a cent up; and coupons take a total down to 0.00, not below.

#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "cart.hpp"
#include "catalog.hpp"
#include "checkout.hpp"
#include "coupon_book.hpp"
#include "fake_gateway.hpp"
#include "inventory.hpp"
#include "pricing.hpp"

using namespace shop;

namespace {

// Prints a quote as a receipt: each line, the subtotal, each promotion,
// each coupon applied, the total, and then each coupon refused, with why.
void show(const Quote& quote) {
    for (const PricedLine& line : quote.lines) {
        std::cout << "  " << line.quantity << " x " << line.name << " @ " << to_string(line.unit) << " = "
                  << to_string(line.total()) << "\n";
    }
    std::cout << "  subtotal " << to_string(quote.subtotal) << "\n";
    for (const Discount& discount : quote.discounts) {
        std::cout << "  " << discount.label << ": -" << to_string(discount.amount) << "\n";
    }
    std::cout << "  after promotions " << to_string(quote.after_promotions) << "\n";
    for (const AppliedCoupon& coupon : quote.coupons) {
        std::cout << "  coupon " << coupon.code << ": -" << to_string(coupon.amount) << "\n";
    }
    std::cout << "  total " << to_string(quote.total) << "\n";
    for (const RejectedCoupon& rejected : quote.rejected) {
        std::cout << "  refused \"" << rejected.entered << "\" (" << to_string(rejected.reason)
                  << "): " << rejected.text << "\n";
    }
}

// One line of text for any answer from submit, as in step 1.
std::string describe(const SubmitResult& result) {
    switch (result.status) {
        case SubmitStatus::placed:
        case SubmitStatus::duplicate: {  // both carry an order, so -> is safe here
            const std::string what = result.status == SubmitStatus::placed ? "placed " : "duplicate: ";
            std::string text = what + result.order->id().str() + ", " + std::string(to_string(result.order->status()));
            if (!result.order->failure().empty()) text += " (" + result.order->failure() + ")";
            return text;
        }
        case SubmitStatus::key_reused: return "refused: the key was used for another request";
        case SubmitStatus::empty_cart: return "refused: the cart is empty";
        case SubmitStatus::unavailable_product: return "refused: a product is no longer sold";
        case SubmitStatus::price_changed: return "refused: the total is now " + to_string(result.quote.total);
        case SubmitStatus::out_of_stock: {
            std::string text = "refused: not enough stock of";
            for (const Sku& sku : result.short_skus) text += " " + sku.str();
            return text;
        }
    }
    return "?";
}

// Where one customer's use of one coupon stands, as a word.
std::string describe(CouponUse use) {
    switch (use) {
        case CouponUse::unused: return "unused";
        case CouponUse::held: return "held";
        case CouponUse::used: return "used";
    }
    return "?";
}

// Adds to the cart, and says so if the cart refused.
void add(Cart& cart, const Sku& sku, int quantity) {
    if (cart.add(sku, quantity) != CartChange::ok) std::cout << "  could not add " << sku.str() << "\n";
}

}  // namespace

int main() {
    // [snippet:demo]
    const Sku tea("tea-500g");
    const Sku mug("mug-blue");
    const Sku kettle("kettle-1l");
    Catalog catalog;
    catalog.add({tea, "Tea, 500 g", Money{450}});
    catalog.add({mug, "Blue mug", dollars(12)});
    catalog.add({kettle, "Kettle, 1 l", dollars(35)});

    Inventory inventory;
    inventory.receive(tea, 10);
    inventory.receive(mug, 5);
    inventory.receive(kettle, 2);

    // The shop's coupons. Each member of Coupon in order: the code, what
    // it takes off, the minimum spend, and "not with promotions".
    CouponBook coupons;
    coupons.add({"SAVE10", PercentOff{10}, Money{}, false});
    coupons.add({"WELCOME15", PercentOff{15}, Money{}, true});
    coupons.add({"TAKE5", AmountOff{dollars(5)}, dollars(30), false});
    coupons.add({"TAKE3", AmountOff{dollars(3)}, Money{}, false});
    coupons.add({"GIFT10", AmountOff{dollars(10)}, Money{}, false});

    std::vector<std::unique_ptr<Promotion>> promotions;
    promotions.push_back(std::make_unique<MultiBuy>("3 for 2 on tea", tea, 3, 2));
    promotions.push_back(std::make_unique<SpendAndSave>("10% off orders of 50.00 or more", dollars(50), 10));
    const Pricer pricer(catalog, std::move(promotions), coupons);

    FakeGateway gateway;
    Checkout checkout(pricer, inventory, coupons, gateway);

    // Alice types four codes, in any case and with stray spaces.
    const CustomerId alice("alice");
    Cart cart;
    add(cart, tea, 3);
    add(cart, mug, 1);
    add(cart, kettle, 1);
    const std::vector<std::string> codes{" save10 ", "welcome15", "take5", "Take3"};
    std::cout << "alice's cart with " << codes.size() << " codes:\n";
    const Quote quote = pricer.quote(cart, alice, codes);
    show(quote);

    gateway.fail_next(true);  // the card is charged; the answer is lost
    const SubmitRequest place{RequestKey("k-1"), alice, quote.total, codes};
    std::cout << "place order: " << describe(checkout.submit(place, cart)) << "\n";
    std::cout << "the button again: " << describe(checkout.submit(place, cart)) << "\n";
    std::cout << "SAVE10 for alice: " << describe(coupons.use("SAVE10", alice)) << "\n";

    // A second order while the first waits: its coupon is not free.
    Cart more;
    add(more, mug, 1);
    std::cout << "alice's next cart, with SAVE10:\n";
    show(pricer.quote(more, alice, {"SAVE10"}));

    std::cout << "retry payments: " << checkout.retry_payments() << " still waiting\n";
    std::cout << "SAVE10 for alice: " << describe(coupons.use("SAVE10", alice)) << "; alice was charged "
              << to_string(gateway.charged(alice)) << " in " << gateway.calls() << " calls\n";
    std::cout << "alice's next cart, with SAVE10 again:\n";
    show(pricer.quote(more, alice, {"SAVE10"}));

    // Bob: no promotion applies, so WELCOME15 is allowed. 15% of 16.50 is
    // 2.475, which rounds half a cent up to 2.48.
    const CustomerId bob("bob");
    gateway.decline(bob);
    Cart bobs;
    add(bobs, tea, 1);
    add(bobs, mug, 1);
    const std::vector<std::string> bobs_codes{"WELCOME15", "TAKE5"};
    std::cout << "bob's cart:\n";
    const Quote bobs_quote = pricer.quote(bobs, bob, bobs_codes);
    show(bobs_quote);
    std::cout << "bob: " << describe(checkout.submit({RequestKey("k-2"), bob, bobs_quote.total, bobs_codes}, bobs))
              << "\n";
    std::cout << "WELCOME15 for bob: " << describe(coupons.use("WELCOME15", bob)) << "\n";

    // Carol: a 10.00 coupon on 4.50 takes 4.50, and leaves nothing for the
    // second; the order is paid without a charge.
    const CustomerId carol("carol");
    Cart carols;
    add(carols, tea, 1);
    const std::vector<std::string> carols_codes{"GIFT10", "TAKE3"};
    std::cout << "carol's cart:\n";
    const Quote carols_quote = pricer.quote(carols, carol, carols_codes);
    show(carols_quote);
    std::cout << "carol: "
              << describe(checkout.submit({RequestKey("k-3"), carol, carols_quote.total, carols_codes}, carols))
              << "; GIFT10 " << describe(coupons.use("GIFT10", carol)) << ", TAKE3 "
              << describe(coupons.use("TAKE3", carol)) << "\n";
    // [/snippet:demo]
}
