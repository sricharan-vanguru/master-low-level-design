#pragma once

// The card provider is outside the system. The lot sees only this
// interface; the tests and the demo give it stand-ins.

#include <cstdint>
#include <string>

namespace parking {

// [snippet:payments]
// The car park's only view of the card provider: an interface with one
// function. ParkingLot holds a reference to "some Payments" and never knows
// whether it is the real network service, the demo's stand-in, or a test's
// fake that records every charge. Swapping one for another needs no change
// to ParkingLot; this is the seam the tests use.
class Payments {
public:
    // Virtual, so a stand-in deleted through a Payments pointer is
    // destroyed correctly.
    virtual ~Payments() = default;
    // `= 0` (pure virtual): Payments has no body for charge, and each
    // provider must supply its own. It is not const: charging a card is
    // an action with an effect, and a fake changes its own record.
    // Takes the amount from the card; false if the provider declines.
    // card_token is what the pay station's reader gives, never a card
    // number.
    virtual bool charge(const std::string& card_token, std::int64_t cents) = 0;
};
// [/snippet:payments]

}  // namespace parking
