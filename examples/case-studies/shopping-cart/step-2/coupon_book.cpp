#include "coupon_book.hpp"

#include <cstddef>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

namespace shop {

void CouponBook::add(Coupon coupon) {
    coupon.code = normalise_code(coupon.code);
    if (coupon.code.empty()) throw std::invalid_argument("a coupon needs a code");
    // std::get_if gives a pointer to the value if the variant holds that
    // type, and nullptr if it holds the other one.
    if (const auto* percent = std::get_if<PercentOff>(&coupon.value)) {
        if (percent->percent < 1 || percent->percent > 100) {
            throw std::invalid_argument("a percentage coupon needs 1 to 100 percent: " + coupon.code);
        }
    } else if (std::get<AmountOff>(coupon.value).amount <= Money{}) {  // the only other kind
        throw std::invalid_argument("an amount coupon needs a positive amount: " + coupon.code);
    }
    if (coupon.minimum_spend < Money{}) {
        throw std::invalid_argument("a minimum spend cannot be negative: " + coupon.code);
    }
    const std::string code = coupon.code;  // a copy: coupon is moved from on the next line
    if (!coupons_.emplace(code, std::move(coupon)).second) throw std::invalid_argument("already a coupon: " + code);
}

const Coupon* CouponBook::find(std::string_view code) const {
    const auto found = coupons_.find(normalise_code(code));
    return found == coupons_.end() ? nullptr : &found->second;
}

CouponUse CouponBook::use(std::string_view code, const CustomerId& customer) const {
    const auto found = uses_.find({normalise_code(code), customer});
    return found == uses_.end() ? CouponUse::unused : found->second;
}

// [snippet:coupon-reserve]
// Checks everything first and only then changes anything, as
// Inventory::reserve does. The keys are built during the checks, so the
// changes are only inserts, which can fail only for lack of memory; if one
// does, the catch block takes out what was put in, so that a throw leaves
// the book as it was.
void CouponBook::reserve(const OrderId& order, const CustomerId& customer, const std::vector<std::string>& codes) {
    if (holds_.count(order) != 0) throw std::logic_error("coupons already held for " + order.str());
    std::vector<UseKey> keys;    // one per code, built before anything changes
    std::set<std::string> seen;  // a code twice is a bug: the Pricer refuses the second
    for (const std::string& entered : codes) {
        std::string code = normalise_code(entered);
        if (coupons_.count(code) == 0) throw std::logic_error("not a coupon: " + code);
        if (use(code, customer) != CouponUse::unused) {
            throw std::logic_error(code + " is not free for " + customer.str());
        }
        if (!seen.insert(code).second) throw std::logic_error(code + " is entered twice");
        keys.emplace_back(std::move(code), customer);
    }

    const auto placed = holds_.emplace(order, std::move(keys)).first;  // keys is moved from now
    std::size_t done = 0;  // how many codes are marked held so far
    try {
        for (const UseKey& key : placed->second) {
            uses_.emplace(key, CouponUse::held);
            ++done;
        }
    } catch (...) {
        // Undo in any order. Each erase uses a key that already exists, so
        // nothing is allocated and nothing can throw; and each key went in
        // new (the checks above made sure no entry existed).
        for (std::size_t i = 0; i < done; ++i) uses_.erase(placed->second[i]);
        holds_.erase(placed);
        throw;  // the same exception, on to the caller
    }
}

// commit and release use the keys stored by reserve. They make no new
// strings, so they allocate nothing, and running out of memory cannot stop
// them half way.
void CouponBook::commit(const OrderId& order) {
    const auto found = holds_.find(order);
    if (found == holds_.end()) throw std::logic_error("no coupons held for " + order.str());
    // at, not []: every held code has an entry, and at would throw rather
    // than quietly add one if that were ever not so.
    for (const UseKey& key : found->second) uses_.at(key) = CouponUse::used;
    holds_.erase(found);  // a second commit or release now throws
}

void CouponBook::release(const OrderId& order) {
    const auto found = holds_.find(order);
    if (found == holds_.end()) throw std::logic_error("no coupons held for " + order.str());
    // No entry in uses_ means unused, so freeing a code is erasing its entry.
    for (const UseKey& key : found->second) uses_.erase(key);
    holds_.erase(found);
}
// [/snippet:coupon-reserve]

}  // namespace shop
