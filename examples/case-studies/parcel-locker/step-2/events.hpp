#pragma once

#include <string>

#include "clock.hpp"
#include "types.hpp"

namespace locker {

// [snippet:events]
// What the bank tells its listeners. Each event is a plain value with
// copies of the facts, not a reference into the bank, so a listener may
// keep it as long as it likes.
struct Deposited {
    ParcelId parcel;
    CompartmentNumber compartment = 0;
    std::string recipient;
    std::string code;  // for the message to the recipient; a log should not keep it
    TimePoint expires_at;
    bool upgraded = false;  // put in a larger compartment than its size
};
struct PickedUp {
    ParcelId parcel;
    CompartmentNumber compartment = 0;
    std::string recipient;
    TimePoint at;
};
struct Expired {
    ParcelId parcel;
    CompartmentNumber compartment = 0;
    std::string recipient;
    TimePoint at;  // when the bank noticed, which may be after expires_at
};

// Observer: anything that wants to hear about deposits, pickups, and
// expiries derives from this and overrides the functions it cares about;
// the others do nothing.
//
// The bank calls a listener only after the change is complete, so a
// listener that asks the bank sees the new state. A listener that throws
// does not undo the change or stop the other listeners: the bank catches
// the exception and counts it (see LockerBank::listener_failures).
class LockerListener {
public:
    virtual ~LockerListener() = default;
    virtual void on_deposited(const Deposited&) {}  // no parameter name: unused here
    virtual void on_picked_up(const PickedUp&) {}
    virtual void on_expired(const Expired&) {}

protected:
    LockerListener() = default;
    LockerListener(const LockerListener&) = default;
    LockerListener& operator=(const LockerListener&) = default;
};
// [/snippet:events]

}  // namespace locker
