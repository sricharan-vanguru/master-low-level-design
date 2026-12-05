#pragma once

#include <string>
#include <variant>

// [snippet:delivery]
// The three ways to get an order, each a small struct holding only the
// data that option needs. No base class, no virtual functions: each is a
// plain value with a defaulted ==.
struct HomeDelivery {
    std::string address;
    bool operator==(const HomeDelivery&) const = default;
};

struct StorePickup {
    std::string store;
    bool operator==(const StorePickup&) const = default;
};

struct Locker {
    std::string locker_id;
    bool operator==(const Locker&) const = default;
};

// A Delivery holds exactly one of the three, chosen when it is made:
// `Delivery choice = Locker{"L-17"};` holds a Locker. The variant stores the
// option inside itself (no pointer, no heap for the option), remembers
// which one it holds, and can be copied and compared with == like the
// structs. `using` gives the long type a short name.
using Delivery = std::variant<HomeDelivery, StorePickup, Locker>;

// Home delivery costs 4.99 and is free from a 50.00 subtotal; pickup is
// free; a locker costs 1.99.
int delivery_fee_cents(const Delivery& delivery, int subtotal_cents);
// "home delivery to 12 Elm Street", "pickup at Riverside", "locker L-17".
std::string describe(const Delivery& delivery);
// [/snippet:delivery]

namespace pattern {

// [snippet:delivery-pattern]
// The same three options as a class hierarchy.
// The base class is an interface: two pure virtual functions (`= 0`) that
// every option must supply. Code holds an option through a pointer or
// reference to DeliveryOption, and each call runs the derived class's
// version. Objects are usually kept in std::unique_ptr<DeliveryOption>,
// so they cannot be copied or compared without extra code.
class DeliveryOption {
public:
    // Virtual, so deleting an option through a DeliveryOption pointer also
    // runs the derived class's destructor (and frees its string).
    virtual ~DeliveryOption() = default;
    virtual int fee_cents(int subtotal_cents) const = 0;
    virtual std::string describe() const = 0;
};

// The three classes mirror the three structs above, but keep their data
// private and give the behaviour as member functions. They have the same
// names as the structs; namespace pattern keeps the two sets apart.
class HomeDelivery final : public DeliveryOption {
public:
    // The address is taken by value and moved into address_.
    explicit HomeDelivery(std::string address);
    int fee_cents(int subtotal_cents) const override;
    std::string describe() const override;

private:
    std::string address_;
};

class StorePickup final : public DeliveryOption {
public:
    explicit StorePickup(std::string store);
    int fee_cents(int subtotal_cents) const override;
    std::string describe() const override;

private:
    std::string store_;
};

class Locker final : public DeliveryOption {
public:
    explicit Locker(std::string locker_id);
    int fee_cents(int subtotal_cents) const override;
    std::string describe() const override;

private:
    std::string locker_id_;
};
// [/snippet:delivery-pattern]

}  // namespace pattern
