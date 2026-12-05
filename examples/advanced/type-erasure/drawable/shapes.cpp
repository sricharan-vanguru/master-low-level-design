#include "shapes.hpp"

#include <cmath>
#include <cstddef>
#include <numbers>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace drawing {

namespace {
std::string number(double value) {
    std::ostringstream out;
    out << value;
    return out.str();
}
}  // namespace

void Circle::draw(Canvas& canvas) const { canvas.add("circle radius " + number(radius)); }

double Circle::area() const { return std::numbers::pi * radius * radius; }

void Rectangle::draw(Canvas& canvas) const {
    canvas.add("rectangle " + number(width) + " by " + number(height));
}

Path::Path(std::string name, std::vector<Point> points)
    : name_(std::move(name)), points_(std::move(points)) {}

void Path::draw(Canvas& canvas) const {
    canvas.add("path " + name_ + " through " + std::to_string(points_.size()) + " points");
}

double Path::area() const {
    // The shoelace formula: half the absolute sum of cross products of
    // neighbouring points, the last joined back to the first.
    double twice = 0;
    for (std::size_t i = 0; i < points_.size(); ++i) {
        const Point& a = points_[i];
        const Point& b = points_[(i + 1) % points_.size()];
        twice += a.x * b.y - b.x * a.y;
    }
    return std::abs(twice) / 2;
}

}  // namespace drawing
