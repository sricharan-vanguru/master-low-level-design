#include <algorithm>
#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "checkout.hpp"
#include "delivery.hpp"
#include "order_status.hpp"
#include "product.hpp"
#include "search.hpp"
#include "sorting.hpp"
#include "stock.hpp"

namespace {

const char* yes_no(bool value) { return value ? "yes" : "no"; }

}  // namespace

int main() {
    const std::vector<Product> catalogue{
        {"kettle", 2999, 4, 3},       {"desk lamp", 1999, 5, 0}, {"notebook", 499, 4, 12},
        {"office chair", 8999, 3, 2}, {"lamp bulb", 299, 5, 40},
    };

    // 1. Strategy, or a comparison passed to the algorithm.
    // [snippet:sort-simple]
    // Copy the catalogue first (catalogue is const, and sorting changes the
    // order of its elements), then sort the copy.
    std::vector<Product> by_price = catalogue;
    // The ranges version of stable_sort takes the whole vector, not a
    // begin/end pair. Its two extra arguments are:
    //   std::ranges::less{}   - the comparison: "is the left value smaller?"
    //   &Product::price_cents - a projection: a pointer to a member, which
    //                           tells the sort to compare each product's
    //                           price_cents rather than the products.
    // Together: cheapest first. Equal prices would keep their old order.
    std::ranges::stable_sort(by_price, std::ranges::less{}, &Product::price_cents);

    std::vector<Product> by_rating = catalogue;
    // A rule with a tie-break needs both products, so it is a lambda that
    // answers "does `a` go before `b`?". [] captures nothing: it needs only
    // its two parameters.
    std::ranges::stable_sort(by_rating, [](const Product& a, const Product& b) {
        if (a.rating != b.rating) {
            return a.rating > b.rating;  // best rated first
        }
        return a.price_cents < b.price_cents;  // then cheapest
    });
    // [/snippet:sort-simple]
    std::cout << "cheapest first: " << names(by_price) << '\n';
    std::cout << "best rated, then cheapest: " << names(by_rating) << '\n';
    std::vector<Product> with_strategy = catalogue;
    pattern::sort_products(with_strategy, pattern::BestRatedThenCheapest{});
    std::cout << "the Strategy version agrees: " << yes_no(with_strategy == by_rating) << '\n';

    // 2. Iterator, or a range-for loop and an algorithm.
    std::cout << "in stock: " << names_in_stock(catalogue) << " (" << count_in_stock(catalogue) << ")\n";
    std::cout << "the Iterator version agrees: "
              << yes_no(pattern::names_in_stock(catalogue) == names_in_stock(catalogue) &&
                        pattern::count_in_stock(catalogue) == count_in_stock(catalogue))
              << '\n';

    // 3. Builder, or an aggregate with designated initializers.
    // [snippet:query-usage]
    // Name the three members this search needs; limit keeps its default, 20.
    // 2500 goes into the std::optional<int>, so there is a maximum of 25.00.
    // search() checks the query first and throws std::invalid_argument if
    // it is bad. Here only "lamp bulb" matches: "desk lamp" costs 19.99 but
    // has no stock.
    const SearchQuery cheap_lamps{.text = "lamp", .max_price_cents = 2500, .in_stock_only = true};
    const std::vector<Product> found = search(catalogue, cheap_lamps);
    // [/snippet:query-usage]
    std::cout << "lamps up to 25.00, in stock: " << names(found) << '\n';
    const SearchQuery built =
        pattern::SearchQueryBuilder{}.text("lamp").max_price_cents(2500).in_stock_only().build();
    std::cout << "the Builder makes the same query: " << yes_no(built == cheap_lamps) << '\n';
    try {
        search(catalogue, SearchQuery{.limit = 0});
    } catch (const std::invalid_argument& error) {
        std::cout << "refused: " << error.what() << '\n';
    }

    // 4. State, or an enum and a function that returns std::optional.
    const std::vector<OrderEvent> events{OrderEvent::pay, OrderEvent::ship, OrderEvent::cancel, OrderEvent::deliver};
    // [snippet:status-usage]
    // The order's status is a plain variable; `events` is pay, ship, cancel,
    // deliver. history records what happened, starting with "placed".
    OrderStatus status = OrderStatus::placed;
    std::string history{name(status)};  // copies the string_view's text into a string
    for (const OrderEvent event : events) {
        // An if with a declaration: `next` is made from after(...), and the
        // if is taken when the optional holds a value. `next` exists only
        // inside this if and its else.
        if (const std::optional<OrderStatus> next = after(status, event)) {
            status = *next;  // * reads the status out of the optional
            // std::string{...} turns the view into a string, so + can join.
            history += " -> " + std::string{name(status)};
        } else {
            // Refused: the status stays as it was, and the refusal is noted.
            history += " (" + std::string{name(event)} + " refused)";
        }
    }
    // [/snippet:status-usage]
    std::cout << "order: " << history << '\n';
    pattern::Order order;
    for (const OrderEvent event : events) {
        order.handle(event);
    }
    std::cout << "the State version ends the same way: " << yes_no(order.status() == status) << '\n';

    // 5. A class hierarchy, or a std::variant of values.
    // [snippet:delivery-usage]
    // Three different options stored directly in one vector, by value: each
    // struct is converted into a Delivery variant that holds it.
    const std::vector<Delivery> options{HomeDelivery{"12 Elm Street"}, StorePickup{"Riverside"}, Locker{"L-17"}};
    // For a subtotal of 34.97, below the 50.00 free-delivery line, the fees
    // print as 4.99, 0.00, and 1.99. money() formats cents as "4.99".
    for (const Delivery& option : options) {
        std::cout << describe(option) << ": " << money(delivery_fee_cents(option, 3497)) << '\n';
    }
    // [/snippet:delivery-usage]
    std::cout << "home delivery from 50.00: " << money(delivery_fee_cents(options.front(), 5000)) << '\n';
    std::vector<std::unique_ptr<pattern::DeliveryOption>> classes;
    classes.push_back(std::make_unique<pattern::HomeDelivery>("12 Elm Street"));
    classes.push_back(std::make_unique<pattern::StorePickup>("Riverside"));
    classes.push_back(std::make_unique<pattern::Locker>("L-17"));
    bool same = true;
    for (std::size_t i = 0; i < options.size(); ++i) {
        same = same && classes[i]->describe() == describe(options[i]) &&
               classes[i]->fee_cents(3497) == delivery_fee_cents(options[i], 3497);
    }
    std::cout << "the class hierarchy agrees: " << yes_no(same) << '\n';

    // 6. Observer with one listener, or a returned value.
    const std::vector<CartLine> cart{{"notebook", 499, 3}, {"kettle", 2999, 1}};
    // [snippet:checkout-usage]
    // The cart is 3 notebooks at 4.99 and a kettle at 29.99: 44.96. The
    // Locker{"L-17"} temporary becomes a Delivery for the call. The result
    // comes straight back, and the caller prints it.
    const Receipt receipt = check_out(cart, Locker{"L-17"});
    std::cout << format_receipt(receipt) << '\n';
    // [/snippet:checkout-usage]

    // [snippet:observer-usage]
    // Local objects are destroyed in reverse order of declaration, so
    // checkout (declared second) goes first, while printer still exists.
    pattern::ReceiptPrinter printer;  // declared first, so it outlives its subscription
    pattern::Checkout checkout;
    checkout.subscribe(printer);  // checkout stores &printer; it does not own it
    // Nothing comes back: the receipt goes to printer.checked_out, and the
    // text is read later with printer.last_printed().
    checkout.check_out(cart, Locker{"L-17"});
    // [/snippet:observer-usage]
    std::cout << "the Observer version prints the same: " << yes_no(printer.last_printed() == format_receipt(receipt))
              << '\n';
}
