#pragma once

// The motors and the drop sensor are hardware. The machine sees only this
// interface; the tests and the demo give it stand-ins.

#include <string>

namespace vending {

// [snippet:dispenser]
class Dispenser {
public:
    virtual ~Dispenser() = default;
    // Turns the slot's motor once. True if the drop sensor saw an item
    // fall; false if the item jammed and nothing reached the tray.
    virtual bool release(const std::string& slot) = 0;
};
// [/snippet:dispenser]

}  // namespace vending
