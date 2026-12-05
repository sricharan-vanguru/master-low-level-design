#include "devices.hpp"

#include <stdexcept>
#include <utility>

ClimateBoard::ClimateBoard(std::string id, double celsius, double humidity_percent)
    : id_{std::move(id)}, celsius_{celsius}, humidity_percent_{humidity_percent} {
    if (id_.empty()) throw std::invalid_argument{"a device needs an id"};
}

void ClimateBoard::install_firmware(const FirmwareImage& image) {
    if (image.version.empty() || image.bytes.empty()) {
        throw std::invalid_argument{"empty firmware image"};
    }
    version_ = image.version;  // a real driver would write the bytes to flash here
}

TempProbe::TempProbe(std::string id, double celsius) : id_{std::move(id)}, celsius_{celsius} {
    if (id_.empty()) throw std::invalid_argument{"a device needs an id"};
}
