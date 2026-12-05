#pragma once

#include "canvas.hpp"

#include <string>
#include <vector>

namespace drawing {

// [snippet:shapes]
// Three shapes with no base class in common. Each has the two operations
// a drawing needs, as const member functions; that is all type erasure
// asks of them. Circle and Rectangle are plain values, so structs.
// Default member values (= 1) mean Circle{} is a unit circle, and
// Circle{2} sets the radius to 2.
struct Circle {
    double radius = 1;

    void draw(Canvas& canvas) const;
    [[nodiscard]] double area() const;
};

struct Rectangle {
    double width = 1;
    double height = 1;

    void draw(Canvas& canvas) const;
    [[nodiscard]] double area() const { return width * height; }
};

// A corner of a Path. It is not a shape: it has no draw or area.
struct Point {
    double x = 0;
    double y = 0;
};

// A closed outline with a name. It owns heap memory, and at 56 bytes on
// this site's compilers it is too big for SmallDrawable's buffer.
class Path {
public:
    // Takes the name and the points by value, and moves them into the
    // members, so a caller that passes temporaries pays for no extra copy.
    Path(std::string name, std::vector<Point> points);

    void draw(Canvas& canvas) const;
    [[nodiscard]] double area() const;  // of the polygon the points outline

private:
    std::string name_;           // printed by draw, as in "path triangle ..."
    std::vector<Point> points_;  // kept on the heap, so a copy allocates
};
// [/snippet:shapes]

}  // namespace drawing
