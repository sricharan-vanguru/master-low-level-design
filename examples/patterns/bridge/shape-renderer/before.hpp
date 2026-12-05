#pragma once

#include <string>
#include <utility>

#include "canvas.hpp"

// One class for every shape in every format.
namespace before {

class Figure {
public:
    virtual ~Figure() = default;
    virtual std::string render() const = 0;

protected:
    Figure() = default;
    Figure(const Figure&) = default;
    Figure& operator=(const Figure&) = default;
};

// [snippet:before]
// A rectangle that can only be written as SVG. It derives from Figure, a
// small interface whose one job is `render()`: return the figure as text.
// The class name joins two separate facts, the shape (Rectangle) and the
// format (Svg), so every new shape or format needs new classes like it.
// `final` means no class may derive from this one.
class SvgRectangle final : public Figure {
public:
    // Stores the top-left corner and the size. The `: name_{value}` list
    // after the colon sets each member before the body runs; the body is
    // empty, so nothing is checked: a zero or negative width is accepted.
    SvgRectangle(Point top_left, int width, int height)
        : top_left_{top_left}, width_{width}, height_{height} {}
    // `override` says this replaces Figure's virtual render(), and makes
    // the compiler check that such a function really exists in Figure.
    std::string render() const override;  // four <line> elements

private:
    Point top_left_;
    int width_;
    int height_;
};

// The same rectangle again, written as plain text. Its data members are
// identical to SvgRectangle's; only render() differs. Nothing links the
// two classes, so a change to one has to be copied to the other by hand.
class TextRectangle final : public Figure {
public:
    TextRectangle(Point top_left, int width, int height)
        : top_left_{top_left}, width_{width}, height_{height} {}
    std::string render() const override;  // four "line" lines

private:
    Point top_left_;
    int width_;
    int height_;
};
// [/snippet:before]

class SvgBadge final : public Figure {
public:
    SvgBadge(Point centre, int radius, std::string label)
        : centre_{centre}, radius_{radius}, label_{std::move(label)} {}
    std::string render() const override;

private:
    Point centre_;
    int radius_;
    std::string label_;
};

class TextBadge final : public Figure {
public:
    TextBadge(Point centre, int radius, std::string label)
        : centre_{centre}, radius_{radius}, label_{std::move(label)} {}
    std::string render() const override;

private:
    Point centre_;
    int radius_;
    std::string label_;
};

class SvgConnector final : public Figure {
public:
    SvgConnector(Point from, Point to) : from_{from}, to_{to} {}
    std::string render() const override;

private:
    Point from_;
    Point to_;
};

class TextConnector final : public Figure {
public:
    TextConnector(Point from, Point to) : from_{from}, to_{to} {}
    std::string render() const override;

private:
    Point from_;
    Point to_;
};

}  // namespace before
