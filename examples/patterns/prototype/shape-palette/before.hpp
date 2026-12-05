#pragma once

#include <memory>

#include "shape.hpp"

namespace before {

std::unique_ptr<Shape> copy_shape(const Shape& shape);

}  // namespace before
