#pragma once

// Shotgun surgery: what each payment method means is spread over four
// functions, which in the real code were in four files; then gathered
// into one.

#include <cstdint>
#include <stdexcept>

namespace shotgun_surgery {

enum class Payment { card, cash, voucher };

namespace flawed {
// [snippet:flawed]
// FLAWED (shown as a smell; do not copy). Four questions about a payment
// method, answered in four functions that lived in four files. Adding a
// payment method means finding and editing all four, and nothing lists them.
//
// In checkout_page.cpp. The name shown to the customer.
inline const char* label(Payment payment) {
    switch (payment) {
    case Payment::card:
        return "Card";
    case Payment::cash:
        return "Cash on delivery";
    case Payment::voucher:
        return "Voucher";
    }
    // Reached only if `payment` holds a number that is not one of the
    // enum's names (possible with a cast). With no default: label, the
    // compiler (-Wswitch) warns if a new method has no case here.
    throw std::invalid_argument("unknown payment");
}

// In pricing.cpp. The extra charge, in cents. Two case labels in a row
// share one return: card and voucher both cost nothing extra.
inline std::int64_t surcharge_cents(Payment payment) {
    switch (payment) {
    case Payment::cash:
        return 50;
    case Payment::card:
    case Payment::voucher:
        return 0;
    }
    throw std::invalid_argument("unknown payment");
}

// In refunds.cpp. Where it goes wrong: there is no switch, so a new
// method is silently refundable (it is not a voucher), and the compiler
// has nothing to warn about.
inline bool refundable(Payment payment) {
    return payment != Payment::voucher;
}

// In courier_app.cpp. The same silent default: a new method means the
// courier collects nothing, because it is not cash.
inline bool courier_collects_money(Payment payment) {
    return payment == Payment::cash;
}
// [/snippet:flawed]
}  // namespace flawed

namespace fixed {
// [snippet:fixed]
// Everything the program knows about a payment method, in one place: one
// member for each of the four old questions.
struct PaymentRules {
    const char* label;
    std::int64_t surcharge_cents;
    bool refundable;
    bool courier_collects_money;
};

// The one function to edit when a method is added. Each case returns all
// four answers at once; {"Card", 0, true, false} fills the members in the
// order they are declared: label, surcharge_cents, refundable,
// courier_collects_money. A new enum value with no case is reported by
// -Wswitch, and a case that gives only three answers is reported by
// -Wmissing-field-initializers. Two bools given in the wrong order are not
// caught, so each method still needs a test of its answers.
inline PaymentRules rules_for(Payment payment) {
    switch (payment) {
    case Payment::card:
        return {"Card", 0, true, false};
    case Payment::cash:
        return {"Cash on delivery", 50, true, true};
    case Payment::voucher:
        return {"Voucher", 0, false, false};
    }
    // As in the flawed version: only a value outside the enum gets here.
    throw std::invalid_argument("unknown payment");
}
// [/snippet:fixed]
}  // namespace fixed

}  // namespace shotgun_surgery
