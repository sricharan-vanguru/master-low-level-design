#include "before.hpp"

#include <sstream>
#include <stdexcept>
#include <utility>

namespace before {

TempProbe::TempProbe(std::string id, double celsius) : id_{std::move(id)}, celsius_{celsius} {}

// [snippet:before-impl]
// The probe has to provide these two functions to compile, but it has no
// humidity sensor and its firmware cannot change. Throwing is its only
// honest answer: std::logic_error means "you should not have asked". The
// type system did not stop the call; only running the program finds it.
double TempProbe::read_humidity_percent() const {
    throw std::logic_error{id_ + ": no humidity sensor"};
}

// The parameter has no name because the body never uses it.
void TempProbe::install_firmware(const FirmwareImage&) {
    throw std::logic_error{id_ + ": firmware is fixed"};
}
// [/snippet:before-impl]

ClimateBoard::ClimateBoard(std::string id, double celsius, double humidity_percent)
    : id_{std::move(id)}, celsius_{celsius}, humidity_percent_{humidity_percent} {}

void ClimateBoard::install_firmware(const FirmwareImage& image) {
    if (image.version.empty() || image.bytes.empty()) {
        throw std::invalid_argument{"empty firmware image"};
    }
    version_ = image.version;
}

// [snippet:before-clients]
// Builds one text line per device, such as "lab-1 21.5 C, 40.0 %". If any
// device throws, the exception leaves the function and the lines already
// built are thrown away with the local vector: the caller gets nothing.
std::vector<std::string> dashboard_lines(const std::vector<const Device*>& devices) {
    std::vector<std::string> lines;
    for (const Device* device : devices) {
        // An ostringstream is an output stream that writes into a string.
        // std::fixed with precision(1) prints one decimal place: 21.5, 40.0.
        std::ostringstream line;
        line.precision(1);
        line << std::fixed << device->id() << ' ' << device->read_celsius() << " C, "
             << device->read_humidity_percent() << " %";  // throws for a probe
        lines.push_back(line.str());  // line.str() is the text written so far
    }
    return lines;
}

// Installs `image` on each device whose version differs, and counts them.
// The probe reports version "factory", which is not "2.1", so it is sent
// an install and throws. Devices earlier in the list are already updated,
// later ones are never tried, and the count is lost with the exception.
int roll_out(const std::vector<Device*>& devices, const FirmwareImage& image) {
    int updated = 0;
    for (Device* device : devices) {
        if (device->firmware_version() != image.version) {
            device->install_firmware(image);  // throws for a probe
            ++updated;
        }
    }
    return updated;
}
// [/snippet:before-clients]

}  // namespace before
