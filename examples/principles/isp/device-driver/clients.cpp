#include "clients.hpp"

#include <sstream>

namespace {
std::string reading_line(const std::string& id, double value, const char* unit) {
    std::ostringstream line;
    line.precision(1);
    line << std::fixed << id << ' ' << value << unit;
    return line.str();
}
}  // namespace

std::vector<std::string> temperature_lines(const std::vector<const Thermometer*>& devices) {
    std::vector<std::string> lines;
    for (const Thermometer* device : devices) {
        lines.push_back(reading_line(device->id(), device->read_celsius(), " C"));
    }
    return lines;
}

std::vector<std::string> humidity_lines(const std::vector<const Hygrometer*>& devices) {
    std::vector<std::string> lines;
    for (const Hygrometer* device : devices) {
        lines.push_back(reading_line(device->id(), device->read_humidity_percent(), " %"));
    }
    return lines;
}

// [snippet:roll-out]
// The same loop as before; only the parameter type changed. Every pointer
// in `devices` is an Updatable, so every device can really be updated.
int roll_out(const std::vector<Updatable*>& devices, const FirmwareImage& image) {
    int updated = 0;
    for (Updatable* device : devices) {
        // Skip devices that already run this version.
        if (device->firmware_version() != image.version) {
            device->install_firmware(image);  // may throw for a bad image
            ++updated;  // reached only if the install did not throw
        }
    }
    return updated;
}
// [/snippet:roll-out]
