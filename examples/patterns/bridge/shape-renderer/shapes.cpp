#include "shapes.hpp"

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

Rectangle::Rectangle(Point top_left, int width, int height)
    : top_left_{top_left}, width_{width}, height_{height} {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument{"a rectangle needs a positive width and height"};
    }
}

Badge::Badge(Point centre, int radius, std::string label)
    : centre_{centre}, radius_{radius}, label_{std::move(label)} {
    if (radius <= 0) {
        throw std::invalid_argument{"a badge needs a positive radius"};
    }
}

// [snippet:shapes-impl]
// The four corners are worked out here, once, for every format. Then the
// four sides are drawn round the rectangle (top, right, bottom, left) by
// asking the canvas for four lines. Which format they come out in is up
// to the canvas: canvas.line(...) is a virtual call, so it runs
// SvgCanvas::line, TextCanvas::line, or a test's canvas, whichever was
// passed in. y grows downwards, so a.y + height_ is the bottom edge.
void Rectangle::draw(Canvas& canvas) const {
    const Point a = top_left_;                   // top left
    const Point b{a.x + width_, a.y};            // top right
    const Point c{a.x + width_, a.y + height_};  // bottom right
    const Point d{a.x, a.y + height_};           // bottom left
    canvas.line(a, b);
    canvas.line(b, c);
    canvas.line(c, d);
    canvas.line(d, a);
}

// A circle, then the label written at the same centre point. label_ is a
// std::string; it converts to the std::string_view that text() takes
// without copying, and the view stays valid because label_ outlives the
// call.
void Badge::draw(Canvas& canvas) const {
    canvas.circle(centre_, radius_);
    canvas.text(centre_, label_);
}

// The line between the two ends, then a dot of radius 1 on each end.
void Connector::draw(Canvas& canvas) const {
    canvas.line(from_, to_);
    canvas.circle(from_, 1);
    canvas.circle(to_, 1);
}

// The loop knows only Shape and Canvas, so it works for every shape on
// every canvas. `const auto& shape` is a read-only reference to each
// unique_ptr in turn (a unique_ptr cannot be copied, so a reference is
// needed anyway). `->` calls draw on the shape the pointer owns, and the
// virtual call picks that shape's own draw.
void draw_all(const std::vector<std::unique_ptr<Shape>>& shapes, Canvas& canvas) {
    for (const auto& shape : shapes) {
        shape->draw(canvas);
    }
}
// [/snippet:shapes-impl]
