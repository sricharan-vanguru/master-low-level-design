#include "checkout.hpp"

#include <stdexcept>
#include <string>
#include <utility>

namespace shop {

// [snippet:submit]
// Five steps, each of which may end the call early with a refusal. Every
// refusal comes before anything is recorded, so it changes nothing and
// the same key can be sent again once the customer has fixed the problem.
SubmitResult Checkout::submit(const SubmitRequest& request, Cart& cart) {
    // 1. A key seen before: a repeat of that request, or a mistake. Compare
    //    the request, not the cart: the first submission emptied it.
    if (const auto found = attempts_.find(request.key); found != attempts_.end()) {
        const Attempt& first = found->second;
        if (first.customer != request.customer || first.expected_total != request.expected_total ||
            first.coupons != request.coupons) {
            return {SubmitStatus::key_reused, std::nullopt, {}, {}};
        }
        // The four values fill the SubmitResult members in order; {} leaves
        // one empty. orders_.at copies the order into the result. Nothing
        // is reserved or charged again: the coupons stay with the first
        // order, held or used, and are not held a second time.
        return {SubmitStatus::duplicate, orders_.at(first.order), {}, {}};
    }

    // 2. Check the cart against today's catalog and what the customer saw.
    //    The quote includes the coupons. A coupon that was refused when
    //    the customer saw the total, and is refused again now, leaves the
    //    total as shown, and the order goes ahead without it. A coupon
    //    whose answer has changed (say, used meanwhile by another order)
    //    changes the total, and the order is refused.
    if (cart.empty()) return {SubmitStatus::empty_cart, std::nullopt, {}, {}};
    Quote quote = pricer_->quote(cart, request.customer, request.coupons);
    // The refusals hand back the quote (moved, not copied), so that the page
    // can show the customer what changed.
    if (!quote.unavailable.empty()) return {SubmitStatus::unavailable_product, std::nullopt, std::move(quote), {}};
    if (quote.total != request.expected_total) {
        return {SubmitStatus::price_changed, std::nullopt, std::move(quote), {}};
    }

    // 3. Reserve the stock, all or nothing.
    // The number is used up only once the order is recorded (below), so a
    // refusal here lets the next order take the same id.
    OrderId id("order-" + std::to_string(next_number_));
    ReserveResult reserved = inventory_->reserve(id, cart.lines());
    if (!reserved.ok) return {SubmitStatus::out_of_stock, std::nullopt, std::move(quote), std::move(reserved.short_skus)};

    // 4. Hold the coupons the quote applied, record the order and the
    //    key. If any of that throws, undo what was done, so that a refusal
    //    of any kind leaves nothing behind.
    //    Three nested try blocks undo in reverse order: if the key cannot
    //    be recorded, the order is erased; if that or the order fails, the
    //    coupons are freed; if anything fails, the stock goes back.
    //    `throw;` passes the same exception on to the caller.
    std::vector<std::string> codes;  // the normalised codes of the coupons applied
    for (const AppliedCoupon& coupon : quote.coupons) codes.push_back(coupon.code);
    Order* order = nullptr;  // points into orders_; a std::map never moves its entries
    try {
        coupons_->reserve(id, request.customer, codes);
        try {
            // emplace returns a pair (iterator, inserted); .first->second is the new Order.
            order = &orders_.emplace(id, Order(id, request.customer, quote)).first->second;
            try {
                attempts_.emplace(request.key, Attempt{request.customer, request.expected_total, request.coupons, id});
            } catch (...) {
                orders_.erase(id);
                throw;
            }
        } catch (...) {
            coupons_->release(id);
            throw;
        }
    } catch (...) {
        inventory_->release(id);
        throw;
    }
    ++next_number_;
    cart.clear();  // the cart is now the order

    // 5. Charge. Whatever the answer, the order exists and the key is used.
    charge(*order);
    return {SubmitStatus::placed, *order, std::move(quote), {}};
}
// [/snippet:submit]

// [snippet:charge]
// Each answer moves the stock, the coupons, and the order together:
// approved sells the stock, marks the coupons used, and marks the order
// paid; declined frees the stock and the coupons and fails the order;
// unavailable changes nothing, so the order can be charged again, and its
// coupons stay held, so that no other order can use them meanwhile.
void Checkout::charge(Order& order) {
    if (order.total() == Money{}) {  // promotions and coupons took it all: nothing to charge
        inventory_->commit(order.id());
        coupons_->commit(order.id());
        order.mark_paid();
        return;
    }
    // The order id is the payment key: a retry of the same order cannot
    // charge twice, even if an earlier attempt was applied and its answer lost.
    const ChargeReply reply = gateway_->charge(order.id().str(), order.customer(), order.total());
    switch (reply.status) {
        case ChargeStatus::approved:
            inventory_->commit(order.id());
            coupons_->commit(order.id());
            order.mark_paid();
            return;
        case ChargeStatus::declined:
            inventory_->release(order.id());
            coupons_->release(order.id());  // the customer may use them on another order
            order.mark_failed(reply.reason);
            return;
        case ChargeStatus::unavailable:
            return;  // no answer: the order waits, and its stock and coupons stay held
        case ChargeStatus::conflict:
            // Each order has its own id and a total that never changes, so
            // this is a bug, not something the customer did.
            throw std::logic_error("the payment key " + order.id().str() + " was used for another charge");
    }
}

// Visits every order and charges only those still waiting. Each charge
// uses the order id as its key, so a charge that was applied before, with
// its answer lost, is answered again rather than taken twice.
std::size_t Checkout::retry_payments() {
    std::size_t waiting = 0;
    for (auto& [id, order] : orders_) {  // auto&: change the stored orders, not copies
        if (order.status() != OrderStatus::awaiting_payment) continue;
        charge(order);
        if (order.status() == OrderStatus::awaiting_payment) ++waiting;
    }
    return waiting;
}
// [/snippet:charge]

const Order* Checkout::find(const OrderId& id) const {
    const auto found = orders_.find(id);
    return found == orders_.end() ? nullptr : &found->second;
}

std::vector<OrderId> Checkout::awaiting_payment() const {
    std::vector<OrderId> ids;
    for (const auto& [id, order] : orders_) {
        if (order.status() == OrderStatus::awaiting_payment) ids.push_back(id);
    }
    return ids;
}

}  // namespace shop
