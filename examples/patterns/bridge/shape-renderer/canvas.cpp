#include "canvas.hpp"

#include <string>
#include <string_view>

namespace {
std::string number(int value) {
    return std::to_string(value);
}

std::string point(Point p) {
    return number(p.x) + "," + number(p.y);
}

// Text inside an SVG element must not contain raw markup characters.
std::string svg_escaped(std::string_view words) {
    std::string out;
    for (const char c : words) {
        switch (c) {
        case '&':
            out += "&amp;";
            break;
        case '<':
            out += "&lt;";
            break;
        case '>':
            out += "&gt;";
            break;
        default:
            out += c;
        }
    }
    return out;
}
}  // namespace

// [snippet:svg-impl]
// Each function builds one SVG element as a string and appends it (+=)
// to elements_. number() is a private helper earlier in this file that
// turns an int into text (std::to_string). Inside a C++ string, \" is a
// double-quote character, which SVG needs round each attribute value.
// For example, line({0, 0}, {40, 0}) adds this line, two spaces in:
//   <line x1="0" y1="0" x2="40" y2="0"/>
void SvgCanvas::line(Point from, Point to) {
    elements_ += "  <line x1=\"" + number(from.x) + "\" y1=\"" + number(from.y) + "\" x2=\"" +
                 number(to.x) + "\" y2=\"" + number(to.y) + "\"/>\n";
}

void SvgCanvas::circle(Point centre, int radius) {
    elements_ += "  <circle cx=\"" + number(centre.x) + "\" cy=\"" + number(centre.y) +
                 "\" r=\"" + number(radius) + "\"/>\n";
}

// The words go through svg_escaped (also earlier in this file), which
// copies them, replacing & with &amp;, < with &lt;, and > with &gt;, so
// a label such as "A&B" cannot break the SVG. This is the only place
// SVG text is written, so no shape can forget to escape.
void SvgCanvas::text(Point at, std::string_view words) {
    elements_ += "  <text x=\"" + number(at.x) + "\" y=\"" + number(at.y) + "\">" +
                 svg_escaped(words) + "</text>\n";
}

// Wraps everything drawn so far in an <svg> element. The xmlns
// attribute names the SVG standard, which browsers expect when an SVG
// file is opened on its own. const: reading out the document changes
// nothing, so it can be called again after more drawing.
std::string SvgCanvas::document() const {
    return "<svg xmlns=\"http://www.w3.org/2000/svg\">\n" + elements_ + "</svg>\n";
}
// [/snippet:svg-impl]

void TextCanvas::line(Point from, Point to) {
    out_ += "line " + point(from) + " to " + point(to) + "\n";
}

void TextCanvas::circle(Point centre, int radius) {
    out_ += "circle at " + point(centre) + ", radius " + number(radius) + "\n";
}

void TextCanvas::text(Point at, std::string_view words) {
    out_ += "text at " + point(at) + ": " + std::string{words} + "\n";
}
