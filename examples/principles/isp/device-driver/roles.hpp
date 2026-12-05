#pragma once

#include <string>

#include "firmware.hpp"

// [snippet:roles]
// One interface per kind of client. Each holds what that client needs,
// and nothing else. Each has the same shape as Device: pure virtual
// functions (`= 0`), a virtual destructor, and protected constructor and
// copy operations, so code holding two role references cannot copy one into
// the other (the "Interfaces" part of the site's C++ idiom reference
// explains why).
// None of them holds data, so a class that inherits several of them gets
// no duplicated state.

// For the dashboard's temperature panel. id() is repeated in every role,
// because every client needs to name the device it is talking about.
class Thermometer {
public:
    virtual ~Thermometer() = default;
    virtual std::string id() const = 0;
    virtual double read_celsius() const = 0;

protected:
    Thermometer() = default;
    Thermometer(const Thermometer&) = default;
    Thermometer& operator=(const Thermometer&) = default;
};

// For the dashboard's humidity panel.
class Hygrometer {
public:
    virtual ~Hygrometer() = default;
    virtual std::string id() const = 0;
    virtual double read_humidity_percent() const = 0;

protected:
    Hygrometer() = default;
    Hygrometer(const Hygrometer&) = default;
    Hygrometer& operator=(const Hygrometer&) = default;
};

// For the firmware updater. The version and the install are used
// together, by the same client, so they stay in one interface.
class Updatable {
public:
    virtual ~Updatable() = default;
    virtual std::string id() const = 0;
    virtual std::string firmware_version() const = 0;
    // Throws std::invalid_argument for an empty image.
    virtual void install_firmware(const FirmwareImage& image) = 0;

protected:
    Updatable() = default;
    Updatable(const Updatable&) = default;
    Updatable& operator=(const Updatable&) = default;
};
// [/snippet:roles]
