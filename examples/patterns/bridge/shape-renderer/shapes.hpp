#pragma once

#include <memory>
#include <string>
#include <vector>

#include "canvas.hpp"

// [snippet:shape]
// The abstraction side of the bridge: what a shape is, in terms of the
// Canvas operations, with no knowledge of any output format.
// draw() is the bridge itself: a shape is handed a canvas and describes
// itself by calling line, circle, and text on it. The canvas is passed by
// reference (Canvas&), so the shape uses the caller's canvas, not a copy,
// and does not own it or keep it after draw returns. The copy operations
// are protected for the same reason as Canvas's: no slicing.
class Shape {
public:
    virtual ~Shape() = default;
    // Pure virtual (= 0): every shape must say how it is drawn. `const`:
    // drawing does not change the shape. The canvas is not const, because
    // drawing writes to it.
    virtual void draw(Canvas& canvas) const = 0;

protected:
    Shape() = default;
    Shape(const Shape&) = default;
    Shape& operator=(const Shape&) = default;
};
// [/snippet:shape]

// [snippet:shapes]
// The refined abstractions: one class per shape, each holding only its
// geometry. None of them mentions SVG or text.
// A rectangle given by its top-left corner and its size.
class Rectangle final : public Shape {
public:
    // The exception it throws is std::invalid_argument, from <stdexcept>.
    Rectangle(Point top_left, int width, int height);  // throws unless both are positive
    void draw(Canvas& canvas) const override;          // four lines

private:
    Point top_left_;
    int width_;
    int height_;
};

// A circle with a label in the middle.
class Badge final : public Shape {
public:
    // The exception it throws is std::invalid_argument. The label is taken
    // by value and moved into the member, so a caller passing a temporary
    // string pays for no extra copy.
    Badge(Point centre, int radius, std::string label);  // throws unless radius is positive
    void draw(Canvas& canvas) const override;

private:
    Point centre_;
    int radius_;
    std::string label_;
};

// A line with a dot at each end. Any two points are accepted, even the
// same point twice, so there is nothing to check.
class Connector final : public Shape {
public:
    Connector(Point from, Point to) : from_{from}, to_{to} {}
    void draw(Canvas& canvas) const override;

private:
    Point from_;
    Point to_;
};

// Draws every shape in `shapes`, in order, on one canvas. The vector is
// read only (const&): draw_all neither copies it nor takes ownership of
// the shapes, which stay owned by the vector's unique_ptrs.
void draw_all(const std::vector<std::unique_ptr<Shape>>& shapes, Canvas& canvas);
// [/snippet:shapes]
