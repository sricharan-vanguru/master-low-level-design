// CS-08 step 1 demo: a cart priced with two promotions, a lost payment
// answer and a second press of the button, a price change, a product out
// of stock, and a declined card.

#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "cart.hpp"
#include "catalog.hpp"
#include "checkout.hpp"
#include "fake_gateway.hpp"
#include "inventory.hpp"
#include "pricing.hpp"

using namespace shop;

namespace {

// Prints a quote as a receipt: each line, the subtotal, each discount,
// and the total.
void show(const Quote& quote) {
    for (const PricedLine& line : quote.lines) {
        std::cout << "  " << line.quantity << " x " << line.name << " @ " << to_string(line.unit) << " = "
                  << to_string(line.total()) << "\n";
    }
    std::cout << "  subtotal " << to_string(quote.subtotal) << "\n";
    for (const Discount& discount : quote.discounts) {
        std::cout << "  " << discount.label << ": -" << to_string(discount.amount) << "\n";
    }
    std::cout << "  total " << to_string(quote.total) << "\n";
}

// One line of text for any answer from submit. A switch over the status,
// with no default, so that a new status that is not described here gets a
// compiler warning.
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

    // The pricer will own the promotions: make each one, then move the
    // whole vector into it. They apply in this order.
    std::vector<std::unique_ptr<Promotion>> promotions;
    promotions.push_back(std::make_unique<MultiBuy>("3 for 2 on tea", tea, 3, 2));
    promotions.push_back(std::make_unique<SpendAndSave>("10% off orders of 50.00 or more", dollars(50), 10));
    const Pricer pricer(catalog, std::move(promotions));

    FakeGateway gateway;
    Checkout checkout(pricer, inventory, gateway);

    const CustomerId alice("alice");
    Cart cart;
    add(cart, tea, 3);
    add(cart, mug, 1);
    add(cart, kettle, 1);
    std::cout << "alice's cart:\n";
    show(pricer.quote(cart));

    gateway.fail_next(true);  // the card is charged; the answer is lost
    // The page showed 50.40 and made the key k-1 for this button.
    const SubmitRequest place{RequestKey("k-1"), alice, Money{5040}};
    std::cout << "place order: " << describe(checkout.submit(place, cart)) << "\n";
    std::cout << "the button again: " << describe(checkout.submit(place, cart)) << "\n";
    // Charges order-1001 again under the same key: the provider answers
    // with the first charge, and does not charge twice.
    std::cout << "retry payments: " << checkout.retry_payments() << " still waiting\n";
    std::cout << "  " << checkout.find(OrderId("order-1001"))->id().str() << " is "
              << to_string(checkout.find(OrderId("order-1001"))->status()) << "; alice was charged "
              << to_string(gateway.charged(alice)) << " in " << gateway.calls() << " calls\n";

    const CustomerId bob("bob");
    Cart bobs;
    add(bobs, kettle, 1);  // shown at 35.00
    catalog.set_price(kettle, dollars(38));
    // The first press is refused, so the key k-2 is not used up and the
    // page can send it again with the new total.
    std::cout << "bob, shown 35.00: " << describe(checkout.submit({RequestKey("k-2"), bob, dollars(35)}, bobs)) << "\n";
    std::cout << "bob, shown 38.00: " << describe(checkout.submit({RequestKey("k-2"), bob, dollars(38)}, bobs)) << "\n";

    const CustomerId carol("carol");
    Cart carols;
    add(carols, kettle, 1);  // the cart accepts it: stock is checked only at checkout
    std::cout << "carol: " << describe(checkout.submit({RequestKey("k-3"), carol, dollars(38)}, carols)) << "\n";

    const CustomerId dave("dave");
    gateway.decline(dave);
    Cart daves;
    add(daves, mug, 2);
    std::cout << "dave: " << describe(checkout.submit({RequestKey("k-4"), dave, dollars(24)}, daves)) << "\n";

    std::cout << "stock (available / reserved / sold):\n";
    for (const Sku& sku : {tea, mug, kettle}) {
        std::cout << "  " << sku.str() << " " << inventory.available(sku) << " / " << inventory.reserved(sku) << " / "
                  << inventory.sold(sku) << "\n";
    }
    // [/snippet:demo]
}
