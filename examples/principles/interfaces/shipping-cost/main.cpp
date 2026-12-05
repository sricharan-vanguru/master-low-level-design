// The same orders, shipped by the class-per-combination design and by
// composed rates.
#include <array>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>

#include "before.hpp"
#include "order.hpp"
#include "rates.hpp"
#include "shipping_options.hpp"

namespace {
std::string euros(int cents) {  // assumes cents >= 0
    return std::to_string(cents / 100) + (cents % 100 < 10 ? ".0" : ".") + std::to_string(cents % 100);
}

void print_line(const std::string& label, int shipping, int total) {
    std::cout << "  " << std::left << std::setw(26) << label << " shipping " << std::right
              << std::setw(5) << euros(shipping) << "  total " << euros(total) << '\n';
}
// [snippet:print-options]
// Quotes one order against every option. The rate is borrowed for one call.
// The order is never copied or changed: the same Order is priced with each
// rate in turn.
void print_options(const std::string& label, const Order& order, const ShippingOptions& options) {
    std::cout << "-- after: one order " << label << ", every option --\n";
    // names() returns a new vector of names, sorted; the loop reads each one.
    for (const std::string& name : options.names()) {
        // A declaration inside the `if`: `price` is the std::optional<Quote>
        // that quote returns, and the if tests it. A full optional counts as
        // true, so the first branch runs only when the rate can ship, and
        // `price->` reaches the Quote inside it. find(name) lends the rate.
        if (const auto price = quote(order, options.find(name))) {
            print_line(name, price->shipping_cents, price->total_cents());
        } else {
            std::cout << "  " << name << ": not available\n";
        }
    }
}
// [/snippet:print-options]
}  // namespace

int main() {
    const Item book{"book", 1800, 400, 2};
    const Item lamp{"lamp", 2900, 1500, 1};

    std::cout << "-- before: one class per combination --\n";
    before::Order post;
    before::ExpressOrder express;
    before::InternationalOrder post_abroad;
    before::InternationalExpressOrder express_abroad;
    before::FreeShippingOrder free_post;
    const std::array<before::Order*, 5> orders{&post, &express, &post_abroad, &express_abroad, &free_post};
    for (before::Order* order : orders) {
        order->add(book);  // the same items, added to five objects
        order->add(lamp);
    }
    print_line("Order", post.shipping_cents(), post.total_cents());
    print_line("ExpressOrder", express.shipping_cents(), express.total_cents());
    print_line("InternationalOrder", post_abroad.shipping_cents(), post_abroad.total_cents());
    print_line("InternationalExpressOrder", express_abroad.shipping_cents(), express_abroad.total_cents());
    print_line("FreeShippingOrder", free_post.shipping_cents(), free_post.total_cents());

    // [snippet:usage]
    // Set up the shop's options once. std::make_unique<PostRate>() creates
    // a PostRate on the heap and returns the std::unique_ptr that owns it;
    // add() takes over that ownership. The offer is built from two of them:
    // the inner make_unique creates the PostRate, and FreeAbove takes it.
    ShippingOptions options;
    options.add("collect in store", std::make_unique<CollectInStore>());
    options.add("courier", std::make_unique<CourierRate>());
    options.add("post", std::make_unique<PostRate>());
    options.add("post, free from 50.00", std::make_unique<FreeAbove>(5000, std::make_unique<PostRate>()));
    // The requirement change: free courier from 80.00 is a new combination,
    // not a new class.
    options.add("courier, free from 80.00",
                std::make_unique<FreeAbove>(8000, std::make_unique<CourierRate>()));

    // Two orders with the same items, one at home and one abroad. Neither
    // is told how it will be shipped. (book and lamp are defined above
    // this snippet: two 18.00 books of 400 g, and a 29.00 lamp of 1500 g.)
    Order home{false};
    home.add(book);
    home.add(lamp);
    Order abroad{true};
    abroad.add(book);
    abroad.add(lamp);

    print_options("at home", home, options);
    print_options("abroad", abroad, options);
    // [/snippet:usage]
}
