#include "before.hpp"

#include <string>

namespace before {
namespace {
std::string n(int value) {
    return std::to_string(value);
}

std::string svg_line(Point a, Point b) {
    return "  <line x1=\"" + n(a.x) + "\" y1=\"" + n(a.y) + "\" x2=\"" + n(b.x) + "\" y2=\"" +
           n(b.y) + "\"/>\n";
}

std::string svg_circle(Point c, int r) {
    return "  <circle cx=\"" + n(c.x) + "\" cy=\"" + n(c.y) + "\" r=\"" + n(r) + "\"/>\n";
}

std::string text_line(Point a, Point b) {
    return "line " + n(a.x) + "," + n(a.y) + " to " + n(b.x) + "," + n(b.y) + "\n";
}

std::string text_circle(Point c, int r) {
    return "circle at " + n(c.x) + "," + n(c.y) + ", radius " + n(r) + "\n";
}
}  // namespace

// [snippet:before-impl]
// Works out the four corners, then writes the four sides as SVG <line>
// elements, going round the rectangle: top, right, bottom, left. Each
// call to svg_line (a private helper earlier in this file) returns one
// line of SVG text between two corners, and `+` joins the four strings into one.
// In SVG, y grows downwards, so "y + height" is the bottom edge.
std::string SvgRectangle::render() const {
    const Point a = top_left_;                   // top left
    const Point b{a.x + width_, a.y};            // top right
    const Point c{a.x + width_, a.y + height_};  // bottom right
    const Point d{a.x, a.y + height_};           // bottom left
    return svg_line(a, b) + svg_line(b, c) + svg_line(c, d) + svg_line(d, a);
}

// The text version. The first four lines are a copy of the geometry
// above; only the helper differs: text_line writes "line 0,0 to 40,0"
// instead of an SVG element. A change to how corners are worked out
// must be made in both functions, and in every future format's class.

std::string TextRectangle::render() const {
    const Point a = top_left_;  // the same corners, worked out again
    const Point b{a.x + width_, a.y};
    const Point c{a.x + width_, a.y + height_};
    const Point d{a.x, a.y + height_};
    return text_line(a, b) + text_line(b, c) + text_line(c, d) + text_line(d, a);
}
// [/snippet:before-impl]

std::string SvgBadge::render() const {
    // No escaping: a label such as "A&B" makes invalid SVG. TextBadge
    // does not need it, and the fix must be remembered here alone.
    return svg_circle(centre_, radius_) + "  <text x=\"" + n(centre_.x) + "\" y=\"" +
           n(centre_.y) + "\">" + label_ + "</text>\n";
}

std::string TextBadge::render() const {
    return text_circle(centre_, radius_) + "text at " + n(centre_.x) + "," + n(centre_.y) + ": " +
           label_ + "\n";
}

std::string SvgConnector::render() const {
    return svg_line(from_, to_) + svg_circle(from_, 1) + svg_circle(to_, 1);
}

std::string TextConnector::render() const {
    return text_line(from_, to_) + text_circle(from_, 1) + text_circle(to_, 1);
}

}  // namespace before
