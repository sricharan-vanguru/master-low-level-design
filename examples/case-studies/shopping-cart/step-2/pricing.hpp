#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "cart.hpp"
#include "catalog.hpp"
#include "coupon.hpp"
#include "coupon_book.hpp"
#include "ids.hpp"
#include "money.hpp"

namespace shop {

// [snippet:quote]
// One cart line at today's price: the name and unit price are copied
// from the catalog when the quote is made, so the quote stays as it was
// if the catalog changes later.
struct PricedLine {
    Sku sku;
    std::string name;
    Money unit;
    int quantity = 0;

    [[nodiscard]] Money total() const { return unit * quantity; }
};

// One line of the "you save" list on a quote.
struct Discount {
    std::string label;  // "3 for 2 on tea"
    Money amount;       // positive: what comes off
};

// What the cart costs now. A quote is a value: made fresh from the cart,
// the catalog, the promotions, and the coupons entered each time, and
// never stored in the cart. Step 2 adds the three coupon members.
struct Quote {
    std::vector<PricedLine> lines;  // lines whose product is still sold
    std::vector<Sku> unavailable;   // lines whose product is not
    Money subtotal;                 // the sum of lines
    std::vector<Discount> discounts;       // the promotions that applied, in order
    Money after_promotions;                // subtotal less promotions: what minimum spends check
    std::vector<AppliedCoupon> coupons;    // in the order applied: the percentage one first
    std::vector<RejectedCoupon> rejected;  // every coupon entered and not applied, with why
    Money total;  // after_promotions less every coupon; never below zero
};
// [/snippet:quote]

// [snippet:promotion]
// A pricing rule the shop runs for everyone: a Strategy. Each one looks at
// the priced lines and the total so far (after earlier promotions) and
// says how much comes off. It does not change anything.
// Why an interface: the shop adds kinds of promotion over time, and the
// Pricer should not change when it does. A new kind is a new class.
class Promotion {
public:
    // virtual: the Pricer deletes promotions through a Promotion pointer,
    // and this makes the derived class's destructor run too.
    virtual ~Promotion() = default;

    [[nodiscard]] virtual std::string label() const = 0;
    // What comes off: zero if the promotion does not apply. Never
    // negative.
    [[nodiscard]] virtual Money discount(const std::vector<PricedLine>& lines, Money so_far) const = 0;

protected:
    // Protected: only a derived class can build or copy the base part, so
    // no one copies a Promotion and loses the derived part ("slicing").
    Promotion() = default;
    Promotion(const Promotion&) = default;
    Promotion& operator=(const Promotion&) = default;
};

// "Buy 3, pay for 2" on one SKU: every full group of buy pays for pay.
// final: no class may derive from it.
class MultiBuy final : public Promotion {
public:
    // Throws std::invalid_argument unless 1 <= pay < buy.
    MultiBuy(std::string label, Sku sku, int buy, int pay);

    [[nodiscard]] std::string label() const override { return label_; }
    [[nodiscard]] Money discount(const std::vector<PricedLine>& lines, Money so_far) const override;

private:
    std::string label_;
    Sku sku_;
    int buy_;
    int pay_;
};

// "10% off orders of 50.00 or more", measured after earlier promotions.
class SpendAndSave final : public Promotion {
public:
    // Throws std::invalid_argument for a threshold below zero or a
    // percent outside 1..100.
    SpendAndSave(std::string label, Money threshold, int percent);

    [[nodiscard]] std::string label() const override { return label_; }
    [[nodiscard]] Money discount(const std::vector<PricedLine>& lines, Money so_far) const override;

private:
    std::string label_;
    Money threshold_;
    int percent_;
};
// [/snippet:promotion]

// [snippet:pricer]
// Prices a cart. It reads the catalog and the coupon book it was given
// (which must outlive it) and owns its promotions, which apply in the
// order given. The coupon rules live here, in apply_coupons, because they
// are pricing rules: which coupons stack, in what order, and how much
// each takes off. The book only says what exists and who used what.
// Ownership in the types: pointers to the catalog and the book (borrowed,
// never deleted here) and a vector of unique_ptr (owned: the promotions
// die with the Pricer). A Pricer can be moved but not copied, because
// unique_ptr cannot be copied.
class Pricer {
public:
    static constexpr std::size_t max_coupons = 2;  // per order

    // Throws std::invalid_argument for a null promotion.
    Pricer(const Catalog& catalog, std::vector<std::unique_ptr<Promotion>> promotions, const CouponBook& coupons);

    // The cart at today's prices, less every promotion that applies.
    // Throws std::logic_error if a promotion returns a negative discount.
    [[nodiscard]] Quote quote(const Cart& cart) const;
    // The same, then the coupons this customer entered, in the order
    // entered. Each one is applied or listed in rejected with a reason.
    [[nodiscard]] Quote quote(const Cart& cart, const CustomerId& customer,
                              const std::vector<std::string>& codes) const;

private:
    void apply_coupons(Quote& quote, const CustomerId& customer, const std::vector<std::string>& codes) const;

    const Catalog* catalog_;  // a pointer, not a reference, so that a Pricer can be assigned
    std::vector<std::unique_ptr<Promotion>> promotions_;
    const CouponBook* coupons_;
};
// [/snippet:pricer]

}  // namespace shop
