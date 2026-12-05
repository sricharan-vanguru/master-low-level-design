#include "scene.hpp"

#include <span>

namespace drawing {

void draw_framed(DrawableRef shape, Canvas& canvas) {
    canvas.add("frame begin");
    shape.draw(canvas);
    canvas.add("frame end");
}

double total_area(std::span<const Drawable> shapes) {
    double total = 0;
    for (const Drawable& shape : shapes) total += shape.area();
    return total;
}

}  // namespace drawing
