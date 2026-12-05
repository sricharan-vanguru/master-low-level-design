#include "image.hpp"

#include <cstddef>
#include <stdexcept>
#include <utility>

Bitmap::Bitmap(std::string name, Size size, std::vector<std::uint8_t> pixels)
    : name_{std::move(name)}, size_{size}, pixels_{std::move(pixels)} {
    if (size_.width <= 0 || size_.height <= 0 ||
        pixels_.size() != static_cast<std::size_t>(size_.width) * static_cast<std::size_t>(size_.height)) {
        throw std::invalid_argument{"the pixels of " + name_ + " do not match its size"};
    }
}
