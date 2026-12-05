#include "delivery.hpp"

#include <utility>

namespace {

constexpr int home_delivery_fee = 499;
constexpr int free_home_delivery_from = 5000;
constexpr int locker_fee = 199;

template <class... Ts>
struct overloaded : Ts... {
    using Ts::operator()...;
};
template <class... Ts>
overloaded(Ts...) -> overloaded<Ts...>;  // needed by Clang 14; C++20 compilers may deduce it

}  // namespace

// [snippet:delivery-impl]
// The fee for one delivery option, in cents. std::visit looks at which
// struct the variant holds and calls the one lambda that takes that
// struct. `overloaded` (defined above this snippet, in an unnamed
// namespace) glues several lambdas into one object with one call
// operator per lambda, so std::visit can choose among them by type.
// Every lambda returns an int, so std::visit returns that int. There is
// no catch-all lambda, so a fourth struct added to Delivery and not
// handled here would make this call fail to compile.
int delivery_fee_cents(const Delivery& delivery, int subtotal_cents) {
    return std::visit(overloaded{
                          // [subtotal_cents] copies the subtotal into this
                          // lambda: only home delivery depends on it.
                          // The parameter has no name: the fee does not
                          // depend on the delivery address.
                          [subtotal_cents](const HomeDelivery&) {
                              return subtotal_cents >= free_home_delivery_from ? 0 : home_delivery_fee;
                          },
                          [](const StorePickup&) { return 0; },
                          [](const Locker&) { return locker_fee; },
                      },
                      delivery);
}

// The text for one option. Same shape: one lambda per struct, each using
// that struct's own member. "home delivery to " + home.address joins a
// string literal and a std::string, giving a std::string, so all three
// lambdas return the same type, as std::visit requires.
std::string describe(const Delivery& delivery) {
    return std::visit(overloaded{
                          [](const HomeDelivery& home) { return "home delivery to " + home.address; },
                          [](const StorePickup& pickup) { return "pickup at " + pickup.store; },
                          [](const Locker& locker) { return "locker " + locker.locker_id; },
                      },
                      delivery);
}
// [/snippet:delivery-impl]

namespace pattern {

HomeDelivery::HomeDelivery(std::string address) : address_{std::move(address)} {}

int HomeDelivery::fee_cents(int subtotal_cents) const {
    return subtotal_cents >= free_home_delivery_from ? 0 : home_delivery_fee;
}

std::string HomeDelivery::describe() const { return "home delivery to " + address_; }

StorePickup::StorePickup(std::string store) : store_{std::move(store)} {}

int StorePickup::fee_cents(int /*subtotal_cents*/) const { return 0; }

std::string StorePickup::describe() const { return "pickup at " + store_; }

Locker::Locker(std::string locker_id) : locker_id_{std::move(locker_id)} {}

int Locker::fee_cents(int /*subtotal_cents*/) const { return locker_fee; }

std::string Locker::describe() const { return "locker " + locker_id_; }

}  // namespace pattern
