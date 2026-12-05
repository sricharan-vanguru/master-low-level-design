#pragma once

// The card provider is outside the system. The lot sees only this
// interface; the tests and the demo give it stand-ins.

#include <cstdint>
#include <string>

namespace parking {

// [snippet:payments]
class Payments {
public:
    virtual ~Payments() = default;
    // Takes the amount from the card; false if the provider declines.
    // card_token is what the pay station's reader gives, never a card
    // number.
    virtual bool charge(const std::string& card_token, std::int64_t cents) = 0;
};
// [/snippet:payments]

}  // namespace parking
