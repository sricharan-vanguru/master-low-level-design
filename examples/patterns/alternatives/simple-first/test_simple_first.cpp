#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "checkout.hpp"
#include "delivery.hpp"
#include "lld_test.hpp"
#include "order_status.hpp"
#include "product.hpp"
#include "search.hpp"
#include "sorting.hpp"
#include "stock.hpp"

namespace {

std::vector<Product> catalogue() {
    return {
        {"kettle", 2999, 4, 3},       {"desk lamp", 1999, 5, 0}, {"notebook", 499, 4, 12},
        {"office chair", 8999, 3, 2}, {"lamp bulb", 299, 5, 40}, {"tea", 499, 2, 0},
    };
}

}  // namespace

// [snippet:tests]
LLD_TEST(a_comparison_sorts_like_the_strategy_classes) {
    std::vector<Product> simple = catalogue();
    std::ranges::stable_sort(simple, std::ranges::less{}, &Product::price_cents);
    std::vector<Product> with_class = catalogue();
    pattern::sort_products(with_class, pattern::CheapestFirst{});
    LLD_CHECK(simple == with_class);
    LLD_CHECK_EQ(names(simple), std::string{"lamp bulb, notebook, tea, desk lamp, kettle, office chair"});  // ties keep order

    std::ranges::stable_sort(simple, [](const Product& a, const Product& b) {
        return a.rating != b.rating ? a.rating > b.rating : a.price_cents < b.price_cents;
    });
    pattern::sort_products(with_class, pattern::BestRatedThenCheapest{});
    LLD_CHECK(simple == with_class);
}

LLD_TEST(a_loop_and_count_if_walk_the_stock_like_the_iterator) {
    const std::vector<std::vector<Product>> cases{{}, {{"a", 1, 1, 0}}, {{"a", 1, 1, 0}, {"b", 1, 1, 2}}, catalogue()};
    for (const std::vector<Product>& products : cases) {
        LLD_CHECK_EQ(names_in_stock(products), pattern::names_in_stock(products));
        LLD_CHECK_EQ(count_in_stock(products), pattern::count_in_stock(products));
    }
    LLD_CHECK_EQ(count_in_stock(catalogue()), std::size_t{4});

    const std::vector<Product> none_in_stock{{"a", 1, 1, 0}};
    pattern::InStockIterator it{none_in_stock};
    LLD_CHECK(!it.has_next());
    LLD_CHECK_THROWS(it.next(), std::out_of_range);
}

LLD_TEST(an_aggregate_query_matches_the_builder_and_is_checked_when_used) {
    LLD_CHECK((pattern::SearchQueryBuilder{}.build() == SearchQuery{}));
    LLD_CHECK((pattern::SearchQueryBuilder{}.text("lamp").limit(5).build() == SearchQuery{.text = "lamp", .limit = 5}));

    for (const SearchQuery& bad : {SearchQuery{.limit = 0}, SearchQuery{.limit = 101}, SearchQuery{.max_price_cents = -1}}) {
        LLD_CHECK_THROWS(check(bad), std::invalid_argument);
        LLD_CHECK_THROWS(search(catalogue(), bad), std::invalid_argument);
    }
    LLD_CHECK_THROWS(pattern::SearchQueryBuilder{}.limit(0).build(), std::invalid_argument);

    LLD_CHECK_EQ(search(catalogue(), SearchQuery{}).size(), std::size_t{6});  // empty text matches all
    LLD_CHECK_EQ(names(search(catalogue(), SearchQuery{.limit = 2})), std::string{"kettle, desk lamp"});
    LLD_CHECK_EQ(names(search(catalogue(), SearchQuery{.max_price_cents = 499})), std::string{"notebook, lamp bulb, tea"});
    LLD_CHECK_EQ(names(search(catalogue(), SearchQuery{.text = "lamp"})), std::string{"desk lamp, lamp bulb"});
}

LLD_TEST(the_enum_and_after_follow_the_same_rules_as_the_state_classes) {
    const std::vector<OrderEvent> all{OrderEvent::pay, OrderEvent::ship, OrderEvent::deliver, OrderEvent::cancel};
    // Every sequence of four events: 256 sequences.
    for (std::size_t code = 0; code < 256; ++code) {
        OrderStatus status = OrderStatus::placed;
        pattern::Order order;
        for (std::size_t step = 0, rest = code; step < 4; ++step, rest /= 4) {
            const OrderEvent event = all[rest % 4];
            const std::optional<OrderStatus> next = after(status, event);
            LLD_CHECK_EQ(order.handle(event), next.has_value());
            if (next) {
                status = *next;
            }
            LLD_CHECK((order.status() == status));
        }
    }
    LLD_CHECK((after(OrderStatus::paid, OrderEvent::cancel) == OrderStatus::cancelled));
    LLD_CHECK(!after(OrderStatus::shipped, OrderEvent::cancel));
    for (const OrderEvent event : all) {
        LLD_CHECK(!after(OrderStatus::delivered, event));
        LLD_CHECK(!after(OrderStatus::cancelled, event));
    }
    LLD_CHECK_EQ(name(OrderStatus::cancelled), std::string_view{"cancelled"});
}

LLD_TEST(the_variant_charges_and_describes_like_the_class_hierarchy) {
    const std::vector<Delivery> values{HomeDelivery{"1 Oak Road"}, StorePickup{"Centre"}, Locker{"L-2"}};
    std::vector<std::unique_ptr<pattern::DeliveryOption>> classes;
    classes.push_back(std::make_unique<pattern::HomeDelivery>("1 Oak Road"));
    classes.push_back(std::make_unique<pattern::StorePickup>("Centre"));
    classes.push_back(std::make_unique<pattern::Locker>("L-2"));
    for (std::size_t i = 0; i < values.size(); ++i) {
        LLD_CHECK_EQ(describe(values[i]), classes[i]->describe());
        for (const int subtotal : {0, 4999, 5000, 9000}) {
            LLD_CHECK_EQ(delivery_fee_cents(values[i], subtotal), classes[i]->fee_cents(subtotal));
        }
    }
    LLD_CHECK_EQ(delivery_fee_cents(values[0], 4999), 499);
    LLD_CHECK_EQ(delivery_fee_cents(values[0], 5000), 0);

    const Delivery copy = values[2];  // a value: copied and compared like an int
    LLD_CHECK((copy == Delivery{Locker{"L-2"}}));
    LLD_CHECK((copy != Delivery{Locker{"L-3"}}));
}

LLD_TEST(a_returned_receipt_carries_what_the_observer_would_be_told) {
    const std::vector<CartLine> cart{{"notebook", 499, 3}, {"kettle", 2999, 1}};
    const Receipt receipt = check_out(cart, Locker{"L-17"});
    LLD_CHECK((receipt == Receipt{4496, 199, "locker L-17"}));
    LLD_CHECK_EQ(receipt.total_cents(), 4695);
    LLD_CHECK_EQ(format_receipt(receipt), std::string{"subtotal 44.96 + locker L-17 1.99 = 46.95"});

    LLD_CHECK_THROWS(check_out({}, Locker{"L-17"}), std::invalid_argument);
    LLD_CHECK_THROWS(check_out({{"x", 100, 0}}, Locker{"L-17"}), std::invalid_argument);
    LLD_CHECK_THROWS(check_out({{"x", -1, 1}}, Locker{"L-17"}), std::invalid_argument);
    LLD_CHECK_EQ(money(5), std::string{"0.05"});
    LLD_CHECK_EQ(money(1250), std::string{"12.50"});
    LLD_CHECK_THROWS(money(-1), std::invalid_argument);

    pattern::ReceiptPrinter first;
    pattern::ReceiptPrinter second;
    pattern::Checkout checkout;
    checkout.subscribe(first);
    checkout.subscribe(second);
    checkout.check_out(cart, Locker{"L-17"});
    LLD_CHECK_EQ(first.last_printed(), format_receipt(receipt));
    LLD_CHECK_EQ(second.last_printed(), format_receipt(receipt));
    checkout.unsubscribe(second);
    checkout.check_out({{"tea", 499, 1}}, StorePickup{"Centre"});
    LLD_CHECK_EQ(first.last_printed(), std::string{"subtotal 4.99 + pickup at Centre 0.00 = 4.99"});
    LLD_CHECK_EQ(second.last_printed(), format_receipt(receipt));  // no longer told
}
// [/snippet:tests]
