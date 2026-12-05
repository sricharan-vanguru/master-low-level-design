#pragma once

#include <string>

#include "firmware.hpp"
#include "roles.hpp"

// [snippet:devices]
// Simulated drivers: each object stands for one physical device, so
// copying is deleted (two objects must not drive one board).

// Every feature, so every role. One id() overrides all three.
// It inherits from three interfaces at once (multiple inheritance). So a
// ClimateBoard* converts to a Thermometer*, a Hygrometer*, or an
// Updatable*, and can be handed to any of the three clients.
class ClimateBoard final : public Thermometer, public Hygrometer, public Updatable {
public:
    // Throws std::invalid_argument for an empty id.
    ClimateBoard(std::string id, double celsius, double humidity_percent);
    // `= delete`: copying a ClimateBoard does not compile.
    ClimateBoard(const ClimateBoard&) = delete;
    ClimateBoard& operator=(const ClimateBoard&) = delete;

    std::string id() const override { return id_; }
    double read_celsius() const override { return celsius_; }
    double read_humidity_percent() const override { return humidity_percent_; }
    std::string firmware_version() const override { return version_; }
    // Throws std::invalid_argument if the image has no version or no bytes,
    // and then keeps the old version. Otherwise records image.version.
    void install_firmware(const FirmwareImage& image) override;

private:
    std::string id_;
    double celsius_;
    double humidity_percent_;
    std::string version_ = "2.0";  // every board starts on version 2.0
};

// Only a thermometer: nothing to refuse. It has no humidity or firmware
// functions at all, so a TempProbe* does not convert to Hygrometer* or
// Updatable*, and passing one to those clients is a compile error.
class TempProbe final : public Thermometer {
public:
    // Throws std::invalid_argument for an empty id.
    TempProbe(std::string id, double celsius);
    TempProbe(const TempProbe&) = delete;
    TempProbe& operator=(const TempProbe&) = delete;

    std::string id() const override { return id_; }
    double read_celsius() const override { return celsius_; }

private:
    std::string id_;
    double celsius_;
};
// [/snippet:devices]
