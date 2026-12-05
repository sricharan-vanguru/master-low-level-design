#pragma once

#include <string>
#include <string_view>

struct Point {
    int x = 0;
    int y = 0;
};

// [snippet:canvas]
// The implementation side of the bridge: the few things every output
// format can do. Shapes are drawn using only these.
// Each function is `virtual ... = 0` ("pure virtual"): Canvas gives no
// body, so it cannot be created on its own, and every concrete canvas
// must write all three. A call through a Canvas& runs the version of
// whichever canvas the reference really refers to. A Point is a small
// struct of two ints, x and y, so it is passed by value. The functions
// return nothing: a canvas keeps what it is given, and the code that
// created it reads the result out afterwards.
class Canvas {
public:
    // Virtual, so that destroying a canvas through a Canvas pointer also
    // runs the derived class's destructor.
    virtual ~Canvas() = default;
    virtual void line(Point from, Point to) = 0;
    virtual void circle(Point centre, int radius) = 0;
    // std::string_view is a read-only view of characters owned by the
    // caller: no copy is made. A canvas that wants to keep the words must
    // copy them before the call returns.
    virtual void text(Point at, std::string_view words) = 0;

protected:
    // Protected: only derived classes can use these. So code holding two
    // Canvas references cannot assign one to the other, which would copy
    // only the Canvas part and not the derived data ("slicing").
    Canvas() = default;
    Canvas(const Canvas&) = default;
    Canvas& operator=(const Canvas&) = default;
};
// [/snippet:canvas]

// [snippet:canvases]
// Writes SVG elements; document() wraps them in an <svg> element.
// Each drawing call appends one element, on its own line, to elements_,
// in the order the calls arrive. text() escapes &, <, and > in the
// words, so every shape's text is made safe in this one place.
class SvgCanvas final : public Canvas {
public:
    // `override` makes the compiler check that each of these really
    // replaces a virtual function of Canvas.
    void line(Point from, Point to) override;
    void circle(Point centre, int radius) override;
    void text(Point at, std::string_view words) override;
    // Returns a new string: the elements so far inside <svg> ... </svg>.
    // It does not clear them, so it can be called more than once.
    // Not part of Canvas: only the code that made this canvas reads it.
    std::string document() const;

private:
    std::string elements_;  // starts empty; each call adds one line
};

// Writes one plain-text line per drawing operation.
// The words are written unchanged: plain text needs no escaping.
class TextCanvas final : public Canvas {
public:
    void line(Point from, Point to) override;
    void circle(Point centre, int radius) override;
    void text(Point at, std::string_view words) override;
    // Returns a const reference to the text so far, without copying it.
    // The reference is valid only while this canvas exists, and later
    // drawing calls change the string it refers to.
    const std::string& str() const { return out_; }

private:
    std::string out_;
};
// [/snippet:canvases]
