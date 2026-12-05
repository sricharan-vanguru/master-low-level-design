#pragma once

#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
#include <variant>

#include "money.hpp"

namespace shop {

// [snippet:coupon]
// New in step 2. A coupon is a code a customer types in. Unlike a
// promotion, which the shop runs for everyone, a coupon applies only when
// entered, and each customer may use each coupon once.

// "10% off": a percentage of what is left after the promotions, rounded
// to the nearest cent, a half cent up (percent_of in money.hpp).
struct PercentOff {
    int percent = 0;  // 1 to 100
};

// "5.00 off": a fixed amount, but never more than what is left.
struct AmountOff {
    Money amount;  // positive
};

// What the coupon takes off. A std::variant holds exactly one of the
// types listed, so a coupon is always one kind, never both or neither, and
// each kind carries only the field it needs.
using CouponValue = std::variant<PercentOff, AmountOff>;

// One coupon, as the shop defines it. A plain value: the CouponBook keeps
// the copy that counts.
struct Coupon {
    std::string code;     // stored normalised: "SAVE10"
    CouponValue value;
    Money minimum_spend;  // compared with the total after promotions; zero for none
    bool not_with_promotions = false;  // refused if any promotion applied
};

// Why a coupon the customer entered was not applied. Every refusal is
// reported, never dropped in silence, so that the page can say why.
enum class CouponRefusal {
    unknown_code,           // no coupon has this code
    entered_twice,          // the same code is already in this request
    already_used,           // this customer used it on a paid order
    held_by_another_order,  // this customer's order that waits for payment holds it
    not_with_promotions,    // this coupon is refused when a promotion applied
    minimum_spend_not_met,  // the total after promotions is below its minimum
    one_percentage_only,    // a percentage coupon is already applied
    too_many_coupons,       // two coupons are already applied
    nothing_to_take_off,    // it would take off 0.00
};

// A short name for each refusal, for logs and tests. The text the
// customer sees is in RejectedCoupon, and can say more.
[[nodiscard]] constexpr std::string_view to_string(CouponRefusal refusal) {
    switch (refusal) {
        case CouponRefusal::unknown_code: return "unknown code";
        case CouponRefusal::entered_twice: return "entered twice";
        case CouponRefusal::already_used: return "already used";
        case CouponRefusal::held_by_another_order: return "held by another order";
        case CouponRefusal::not_with_promotions: return "not with promotions";
        case CouponRefusal::minimum_spend_not_met: return "minimum spend not met";
        case CouponRefusal::one_percentage_only: return "one percentage only";
        case CouponRefusal::too_many_coupons: return "too many coupons";
        case CouponRefusal::nothing_to_take_off: return "nothing to take off";
    }
    return "?";  // not reached for a valid value; see to_string(OrderStatus)
}

// A coupon that was applied, and what it took off.
struct AppliedCoupon {
    std::string code;  // normalised
    Money amount;      // positive
};

// A coupon that was not applied: the code as the customer typed it, the
// reason as a value a program can test, and a sentence for the customer.
struct RejectedCoupon {
    std::string entered;
    CouponRefusal reason = CouponRefusal::unknown_code;
    std::string text;
};

// The form a code is stored and looked up in: spaces, tabs, and line
// breaks trimmed from both ends, and letters upper-cased, so that
// " save10 " finds SAVE10. Spaces inside the code are kept.
// std::isspace and std::toupper need an unsigned char: a plain char can be
// negative, and passing a negative value (other than EOF) is undefined.
[[nodiscard]] inline std::string normalise_code(std::string_view entered) {
    std::size_t first = 0;
    std::size_t last = entered.size();  // one past the last character kept
    while (first < last && std::isspace(static_cast<unsigned char>(entered[first])) != 0) ++first;
    while (last > first && std::isspace(static_cast<unsigned char>(entered[last - 1])) != 0) --last;
    std::string code(entered.substr(first, last - first));
    for (char& c : code) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return code;
}
// [/snippet:coupon]

}  // namespace shop
