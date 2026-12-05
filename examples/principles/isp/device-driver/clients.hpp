#pragma once

#include <string>
#include <vector>

#include "firmware.hpp"
#include "roles.hpp"

// [snippet:clients]
// Each client asks for the role it uses. The pointers are not owned and
// must not be null; the devices must outlive the call.
std::vector<std::string> temperature_lines(const std::vector<const Thermometer*>& devices);
std::vector<std::string> humidity_lines(const std::vector<const Hygrometer*>& devices);

// Installs `image` on every device whose version differs, in order, and
// returns how many it updated. If an install throws, the devices before
// it keep the new version and the rest are not touched.
int roll_out(const std::vector<Updatable*>& devices, const FirmwareImage& image);
// [/snippet:clients]
