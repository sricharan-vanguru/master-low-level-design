// PRC-08 task 4, reference solution. Each kind of alert is its own small
// struct holding only its own fields and its own rules, and an Alert is a
// std::variant of those structs. The factory functions, describe, priority,
// channel, and channel_name keep their signatures, so every caller and every
// characterization test (start/tests) is unchanged. Adding a kind now means
// one new struct, one name in the variant, and one factory, all in one place;
// the compiler refuses a kind that lacks one of the three rules.
#pragma once

#include <concepts>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

namespace prc_refactor_alerts {

enum class Channel { email, sms, push };

// Whole pounds only: integer division drops the pence, rounding toward zero.
// -2050 becomes "-20", and -50 becomes "0".
inline std::string pounds(std::int64_t pence) { return std::to_string(pence / 100); }

// [snippet:kinds]
// What every kind of alert must provide. A kind without one of these, or with
// the wrong return type, fails to compile where describe or priority visits it.
template <class T>
concept AlertKind = requires(const T& alert) {
    { alert.describe() } -> std::same_as<std::string>;
    { alert.priority() } -> std::same_as<int>;  // 1 is low, 3 is urgent
    { alert.usual_channel() } -> std::same_as<Channel>;
};

struct LowBalance {
    std::string account;
    std::int64_t balance_pence = 0;
    std::int64_t threshold_pence = 0;

    std::string describe() const {
        return account + ": balance " + pounds(balance_pence) + " is below " +
               pounds(threshold_pence);
    }
    int priority() const { return balance_pence < 0 ? 3 : 2; }  // overdrawn is urgent
    Channel usual_channel() const { return Channel::email; }
};

struct LargePayment {
    std::string account;
    std::int64_t amount_pence = 0;
    std::string payee;

    std::string describe() const {
        return account + ": payment of " + pounds(amount_pence) + " to " + payee;
    }
    int priority() const { return amount_pence >= 100000 ? 3 : 1; }  // 1,000 pounds or more
    Channel usual_channel() const { return Channel::push; }
};

struct NewDevice {
    std::string account;
    std::string device;
    std::string city;

    std::string describe() const { return account + ": sign-in from " + device + " in " + city; }
    int priority() const { return 3; }
    Channel usual_channel() const { return Channel::push; }
};

// An Alert holds exactly one of the kinds, by value, so it can no longer
// carry a field that does not belong to its kind.
using Alert = std::variant<LowBalance, LargePayment, NewDevice>;
// [/snippet:kinds]

inline Alert low_balance_alert(std::string account, std::int64_t balance_pence,
                               std::int64_t threshold_pence) {
    return LowBalance{std::move(account), balance_pence, threshold_pence};
}

inline Alert large_payment_alert(std::string account, std::int64_t amount_pence,
                                 std::string payee) {
    return LargePayment{std::move(account), amount_pence, std::move(payee)};
}

inline Alert new_device_alert(std::string account, std::string device, std::string city) {
    return NewDevice{std::move(account), std::move(device), std::move(city)};
}

// [snippet:visit]
// std::visit calls the lambda with whichever kind the Alert holds. The lambda
// is a template (its parameter is `auto`), constrained by the concept, so the
// compiler makes one copy of it per kind and checks each kind has the rule.
inline std::string describe(const Alert& alert) {
    return std::visit([](const AlertKind auto& kind) { return kind.describe(); }, alert);
}

inline int priority(const Alert& alert) {
    return std::visit([](const AlertKind auto& kind) { return kind.priority(); }, alert);
}

// The rule that is the same for every kind stays here, in one place: urgent
// alerts go by text message. Others go the way their kind usually goes.
inline Channel channel(const Alert& alert) {
    if (priority(alert) == 3) {
        return Channel::sms;
    }
    return std::visit([](const AlertKind auto& kind) { return kind.usual_channel(); }, alert);
}
// [/snippet:visit]

inline std::string channel_name(Channel channel) {
    switch (channel) {
        case Channel::email:
            return "email";
        case Channel::sms:
            return "sms";
        case Channel::push:
            return "push";
    }
    throw std::logic_error("unknown channel");  // only for a value cast in by hand
}

}  // namespace prc_refactor_alerts
