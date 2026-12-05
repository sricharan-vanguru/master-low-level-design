#pragma once

// The card provider is outside the system. The machine sees only this
// interface; the tests and the demo give it stand-ins.

#include <cstdint>
#include <optional>
#include <string>

namespace vending {

// [snippet:card-payments]
// The provider's name for one reservation, needed later to capture or
// cancel it. A struct around the number, rather than a bare std::uint64_t,
// so it cannot be mixed up with an amount or any other number by accident.
// `= default` asks the compiler to write == (compare the values).
struct AuthorizationId {
    std::uint64_t value = 0;
    friend bool operator==(const AuthorizationId&, const AuthorizationId&) = default;
};

// The card provider, as the machine sees it: an interface with three calls,
// reserve (authorize), take (capture), and release (cancel). The machine
// holds a CardPayments& and does not own it; tests give it a fake.
class CardPayments {
public:
    virtual ~CardPayments() = default;  // so a derived class is destroyed properly
    // Reserves the amount on the card; nothing if the provider declines.
    // card_token is what the reader gives, never a card number. May
    // throw if the provider cannot be reached; nothing is reserved then.
    // The std::optional is empty for "declined" and holds the id otherwise.
    virtual std::optional<AuthorizationId> authorize(const std::string& card_token,
                                                     std::int64_t cents) = 0;
    // Takes the reserved money. Called only after the item has dropped,
    // so it must not fail here: an implementation that cannot reach the
    // provider queues the capture and sends it later. noexcept promises that
    // no exception leaves the function; if one did, the program would stop.
    virtual void capture(AuthorizationId id) noexcept = 0;
    // Releases the reservation; the customer pays nothing. Queued the same
    // way if the provider cannot be reached.
    virtual void cancel(AuthorizationId id) noexcept = 0;
};
// [/snippet:card-payments]

}  // namespace vending
