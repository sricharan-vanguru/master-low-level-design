#pragma once

#include <string>
#include <vector>

#include "firmware.hpp"

namespace before {

// [snippet:before]
// Every feature of every device, in one interface. An interface here is a
// class with only pure virtual functions (`= 0`): it says what a device can
// be asked, and each device class supplies the code. Every class derived
// from Device must implement all five, whether the hardware has the
// feature or not. That is the problem this page is about.
class Device {
public:
    // Virtual destructor: deleting a device through a Device* runs the right
    // derived destructor.
    virtual ~Device() = default;
    virtual std::string id() const = 0;
    virtual double read_celsius() const = 0;
    virtual double read_humidity_percent() const = 0;
    virtual std::string firmware_version() const = 0;
    virtual void install_firmware(const FirmwareImage& image) = 0;

protected:
    // Protected: only derived classes may construct or copy the Device part.
    // So code holding two Device& cannot write `a = b;`, which would copy
    // only the Device part of one object into the other (slicing). See the
    // "Interfaces" part of the site's C++ idiom reference.
    Device() = default;
    Device(const Device&) = default;
    Device& operator=(const Device&) = default;
};

// A temperature probe: no humidity sensor, firmware fixed at the factory.
// It must still implement all five functions. For the two it cannot honour,
// the only choice left is to throw, and firmware_version answers with a
// made-up "factory". A caller holding a Device has no way to know in
// advance which devices will throw.
// `final`: no class may derive from TempProbe. `override` asks the compiler
// to check that each function really replaces one declared in Device.
class TempProbe final : public Device {
public:
    TempProbe(std::string id, double celsius);
    std::string id() const override { return id_; }
    double read_celsius() const override { return celsius_; }
    double read_humidity_percent() const override;  // throws std::logic_error
    std::string firmware_version() const override { return "factory"; }
    void install_firmware(const FirmwareImage& image) override;  // throws std::logic_error

private:
    std::string id_;
    double celsius_;
};

// The dashboard and the updater each use part of Device: the dashboard
// reads id and the two readings; the updater uses id, firmware_version,
// and install_firmware. Both take pointers to the full Device, so both
// depend on all five functions. The pointers are not owned.
std::vector<std::string> dashboard_lines(const std::vector<const Device*>& devices);
int roll_out(const std::vector<Device*>& devices, const FirmwareImage& image);
// [/snippet:before]

// A board with every feature (same as the new ClimateBoard).
class ClimateBoard final : public Device {
public:
    ClimateBoard(std::string id, double celsius, double humidity_percent);
    std::string id() const override { return id_; }
    double read_celsius() const override { return celsius_; }
    double read_humidity_percent() const override { return humidity_percent_; }
    std::string firmware_version() const override { return version_; }
    void install_firmware(const FirmwareImage& image) override;

private:
    std::string id_;
    double celsius_;
    double humidity_percent_;
    std::string version_ = "2.0";
};

}  // namespace before
