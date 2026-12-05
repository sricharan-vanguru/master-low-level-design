#pragma once

#include <string>
#include <vector>

struct FirmwareImage {
    std::string version;
    std::vector<unsigned char> bytes;
};
