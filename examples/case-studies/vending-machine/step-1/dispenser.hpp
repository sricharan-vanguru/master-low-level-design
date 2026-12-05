#pragma once

// The motors and the drop sensor are hardware. The machine sees only this
// interface; the tests and the demo give it stand-ins.

#include <string>

namespace vending {

// [snippet:dispenser]
// The machine's only view of the motors: an interface, a class that says
// what can be asked (release) and leaves how to its derived classes. A real
// machine would be given a class that drives the hardware; the demo and the
// tests give it a stand-in that pretends. The machine holds a Dispenser&
// and never knows which one it got.
class Dispenser {
public:
    // A virtual destructor, so that deleting a stand-in through a
    // Dispenser pointer runs the stand-in's own destructor too.
    virtual ~Dispenser() = default;
    // `= 0` makes release pure virtual: Dispenser has no body for it, and
    // every class derived from it must provide one before it can be
    // created (the stand-ins mark theirs `override`).
    // Turns the slot's motor once. True if the drop sensor saw an item
    // fall; false if the item jammed and nothing reached the tray.
    virtual bool release(const std::string& slot) = 0;
};
// [/snippet:dispenser]

}  // namespace vending
