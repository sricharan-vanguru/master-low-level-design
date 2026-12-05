#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "before.hpp"
#include "canvas.hpp"
#include "lld_test.hpp"
#include "shapes.hpp"

// [snippet:before-tests]
// LLD_TEST(name) defines one test, and LLD_CHECK(condition) records a
// failure if the condition is false. Both come from the site's small test
// header, lld_test.hpp.
//
// Sets up the same 4 x 2 rectangle at (0, 0) in both formats and proves
// that each class worked out the right-hand side, from corner (4, 0) to
// corner (4, 2), on its own. text.find(part) returns the position of `part`
// in the text, or std::string::npos ("not found"), so `!= npos` means "contains".
// The only way to check the geometry is to search each format's output.
LLD_TEST(before_each_format_repeats_the_geometry) {
    // Each line builds a temporary rectangle, calls render() on it, and
    // keeps only the string; the rectangle is destroyed straight after.
    const std::string svg = before::SvgRectangle{{0, 0}, 4, 2}.render();
    const std::string text = before::TextRectangle{{0, 0}, 4, 2}.render();
    LLD_CHECK(svg.find("x2=\"4\" y2=\"2\"") != std::string::npos);
    LLD_CHECK(text.find("line 4,0 to 4,2") != std::string::npos);
}

// Every SVG class that writes text must escape it itself; SvgBadge does not.
// This test passes because of the bug: it proves the raw "A&B" reaches the
// SVG output, where valid SVG would need "A&amp;B".
LLD_TEST(before_each_svg_class_must_remember_to_escape) {
    const std::string svg = before::SvgBadge{{0, 0}, 3, "A&B"}.render();
    LLD_CHECK(svg.find(">A&B<") != std::string::npos);  // invalid SVG
}
// [/snippet:before-tests]

// [snippet:recording]
// A canvas that records each call, so shapes can be tested without any
// real output format.
// It is a third implementor, written only for the tests. Each drawing
// call appends one short string to `calls`, such as "line 1,2 5,2" or
// "circle 5,5 2", so a test can compare the whole list of calls, in order,
// with the list it expects. `calls` is public so the tests can read it.
class RecordingCanvas final : public Canvas {
public:
    void line(Point a, Point b) override { calls.push_back("line " + at(a) + " " + at(b)); }
    void circle(Point c, int r) override { calls.push_back("circle " + at(c) + " " + std::to_string(r)); }
    void text(Point p, std::string_view words) override {
        calls.push_back("text " + at(p) + " " + std::string{words});
    }
    std::vector<std::string> calls;

private:
    // Turns a point into "x,y" text, for example Point{1, 2} into "1,2".
    // static: it uses no member of the canvas.
    static std::string at(Point p) { return std::to_string(p.x) + "," + std::to_string(p.y); }
};
// [/snippet:recording]

// [snippet:tests]
// static_assert is checked by the compiler, not when the tests run: if the
// condition is false, the file does not compile. std::is_abstract_v<T> is
// true for a class with a pure virtual function, which cannot be created
// on its own. So neither interface can be used as a finished class.
static_assert(std::is_abstract_v<Shape> && std::is_abstract_v<Canvas>);

// Draws a rectangle with its top-left corner at (1, 2), 4 wide and 3 high,
// and proves it is exactly four lines round its corners (1,2), (5,2),
// (5,5), (1,5), in that order: 1 + 4 = 5 across and 2 + 3 = 5 down.
LLD_TEST(a_rectangle_is_four_lines_round_its_corners) {
    RecordingCanvas canvas;
    // A temporary Rectangle, drawn once onto the canvas, then destroyed.
    Rectangle{{1, 2}, 4, 3}.draw(canvas);
    const std::vector<std::string> expected{"line 1,2 5,2", "line 5,2 5,5", "line 5,5 1,5",
                                            "line 1,5 1,2"};
    LLD_CHECK(canvas.calls == expected);
}

// Draws a badge and then a connector onto one recording canvas, and proves
// that both are made from the same three operations, in the order each
// draw() makes them: the badge's circle and text, then the connector's line
// and its two radius-1 dots.
LLD_TEST(a_badge_and_a_connector_use_the_same_operations) {
    RecordingCanvas canvas;
    Badge{{5, 5}, 2, "hi"}.draw(canvas);
    Connector{{0, 0}, {9, 0}}.draw(canvas);
    const std::vector<std::string> expected{"circle 5,5 2", "text 5,5 hi", "line 0,0 9,0",
                                            "circle 0,0 1", "circle 9,0 1"};
    LLD_CHECK(canvas.calls == expected);
}

// Calls text() straight on an SVG canvas, with no shape at all, and proves
// that &, <, and > come out escaped. Because every shape writes text through
// this one function, testing it here covers every shape.
// LLD_CHECK_EQ(actual, expected) fails unless the two are equal, and on
// failure prints both values. Two string
// literals written next to each other are joined into one by the compiler.
LLD_TEST(the_svg_canvas_escapes_text_for_every_shape) {
    SvgCanvas svg;
    svg.text({0, 0}, "A&B <c>");
    LLD_CHECK_EQ(svg.document(), std::string{"<svg xmlns=\"http://www.w3.org/2000/svg\">\n"
                                             "  <text x=\"0\" y=\"0\">A&amp;B &lt;c&gt;</text>\n"
                                             "</svg>\n"});
}

// Builds a one-shape picture (a connector from (0, 0) to (3, 0)) and draws
// the same vector on both real canvases: the text canvas must give exactly
// three lines, and the SVG document must contain the connector's <line>.
LLD_TEST(both_canvases_draw_the_same_shapes) {
    std::vector<std::unique_ptr<Shape>> shapes;
    shapes.push_back(std::make_unique<Connector>(Point{0, 0}, Point{3, 0}));
    TextCanvas text;
    draw_all(shapes, text);
    LLD_CHECK_EQ(text.str(), std::string{"line 0,0 to 3,0\n"
                                         "circle at 0,0, radius 1\n"
                                         "circle at 3,0, radius 1\n"});
    SvgCanvas svg;
    draw_all(shapes, svg);
    LLD_CHECK(svg.document().find("<line x1=\"0\" y1=\"0\" x2=\"3\" y2=\"0\"/>") !=
              std::string::npos);
}

// Draws the same 4 x 2 rectangle with the new classes and the old ones, and
// proves the outputs are identical. The old SVG class writes only the four
// <line> elements, so the expected document is that text wrapped in the
// same <svg> opening and closing lines that document() adds.
LLD_TEST(the_after_version_matches_the_before_version) {
    const Rectangle box{{0, 0}, 4, 2};
    const std::string old_svg = before::SvgRectangle{{0, 0}, 4, 2}.render();
    const std::string old_text = before::TextRectangle{{0, 0}, 4, 2}.render();
    SvgCanvas svg;
    box.draw(svg);
    LLD_CHECK_EQ(svg.document(), "<svg xmlns=\"http://www.w3.org/2000/svg\">\n" + old_svg + "</svg>\n");
    TextCanvas text;
    box.draw(text);
    LLD_CHECK_EQ(text.str(), old_text);
}

// LLD_CHECK_THROWS(expression, type) fails unless evaluating the expression
// throws an exception of that type. Here each expression only constructs a
// shape: a zero width, a negative height, and a zero radius must each be
// refused with std::invalid_argument.
LLD_TEST(shapes_refuse_sizes_that_cannot_be_drawn) {
    LLD_CHECK_THROWS(Rectangle({0, 0}, 0, 5), std::invalid_argument);
    LLD_CHECK_THROWS(Rectangle({0, 0}, 5, -1), std::invalid_argument);
    LLD_CHECK_THROWS(Badge({0, 0}, 0, "x"), std::invalid_argument);
}
// [/snippet:tests]
