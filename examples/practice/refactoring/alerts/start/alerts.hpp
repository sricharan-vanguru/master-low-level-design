// PRC-08 task 4, start code. It works, and the characterization tests in
// tests/characterization.cpp pass, but each kind of alert is spread over
// five places: its fields in a struct shared by all kinds, its factory, and a
// switch in each of describe, priority, and channel. The bank adds a new
// kind of alert every few months, and each one means editing all of them.
// Nothing stops an Alert from carrying fields that do not belong to its kind.
#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

namespace prc_refactor_alerts {

enum class AlertKind { low_balance, large_payment, new_device };
enum class Channel { email, sms, push };

// One struct for every kind; each field means something for one kind only.
struct Alert {
    AlertKind kind = AlertKind::low_balance;
    std::string account;
    std::int64_t balance_pence = 0;    // low_balance only
    std::int64_t threshold_pence = 0;  // low_balance only
    std::int64_t amount_pence = 0;     // large_payment only
    std::string payee;                 // large_payment only
    std::string device;                // new_device only
    std::string city;                  // new_device only
};

inline Alert low_balance_alert(std::string account, std::int64_t balance_pence,
                               std::int64_t threshold_pence) {
    Alert alert;
    alert.kind = AlertKind::low_balance;
    alert.account = std::move(account);
    alert.balance_pence = balance_pence;
    alert.threshold_pence = threshold_pence;
    return alert;
}

inline Alert large_payment_alert(std::string account, std::int64_t amount_pence,
                                 std::string payee) {
    Alert alert;
    alert.kind = AlertKind::large_payment;
    alert.account = std::move(account);
    alert.amount_pence = amount_pence;
    alert.payee = std::move(payee);
    return alert;
}

inline Alert new_device_alert(std::string account, std::string device, std::string city) {
    Alert alert;
    alert.kind = AlertKind::new_device;
    alert.account = std::move(account);
    alert.device = std::move(device);
    alert.city = std::move(city);
    return alert;
}

// Whole pounds only: integer division drops the pence, rounding toward zero.
// -2050 becomes "-20", and -50 becomes "0".
inline std::string pounds(std::int64_t pence) { return std::to_string(pence / 100); }

inline std::string describe(const Alert& alert) {
    switch (alert.kind) {
        case AlertKind::low_balance:
            return alert.account + ": balance " + pounds(alert.balance_pence) +
                   " is below " + pounds(alert.threshold_pence);
        case AlertKind::large_payment:
            return alert.account + ": payment of " + pounds(alert.amount_pence) + " to " +
                   alert.payee;
        case AlertKind::new_device:
            return alert.account + ": sign-in from " + alert.device + " in " + alert.city;
    }
    // Every enumerator returns above; this is reached only for a value cast
    // into the enum by hand. The same two lines end every switch here.
    throw std::logic_error("unknown alert kind");
}

// 1 is low, 3 is urgent.
inline int priority(const Alert& alert) {
    switch (alert.kind) {
        case AlertKind::low_balance:
            return alert.balance_pence < 0 ? 3 : 2;  // overdrawn is urgent
        case AlertKind::large_payment:
            return alert.amount_pence >= 100000 ? 3 : 1;  // 1,000 pounds or more
        case AlertKind::new_device:
            return 3;
    }
    throw std::logic_error("unknown alert kind");
}

// Urgent alerts go by text message, whatever their kind. Others go the way
// their kind usually goes.
inline Channel channel(const Alert& alert) {
    if (priority(alert) == 3) {
        return Channel::sms;
    }
    switch (alert.kind) {
        case AlertKind::low_balance:
            return Channel::email;
        case AlertKind::large_payment:
        case AlertKind::new_device:
            return Channel::push;
    }
    throw std::logic_error("unknown alert kind");
}

inline std::string channel_name(Channel channel) {
    switch (channel) {
        case Channel::email:
            return "email";
        case Channel::sms:
            return "sms";
        case Channel::push:
            return "push";
    }
    throw std::logic_error("unknown channel");
}

}  // namespace prc_refactor_alerts
