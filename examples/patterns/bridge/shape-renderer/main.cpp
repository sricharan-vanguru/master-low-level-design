#include <iostream>
#include <memory>
#include <vector>

#include "before.hpp"
#include "canvas.hpp"
#include "shapes.hpp"

int main() {
    // [snippet:before-usage]
    // The same rectangle twice, once per format: top-left corner (0, 0),
    // 40 wide and 20 high. `{0, 0}` builds the Point argument in place.
    // `before::` names the namespace the old classes live in, so they do
    // not clash with the new ones. To draw one shape in two formats, the
    // caller has to pick, and construct, two different classes.
    const before::SvgRectangle svg_box{{0, 0}, 40, 20};
    const before::TextRectangle text_box{{0, 0}, 40, 20};
    std::cout << "before, SVG:\n" << svg_box.render();
    std::cout << "before, text:\n" << text_box.render();
    // [/snippet:before-usage]

    // [snippet:usage]
    // One picture, built once. The vector owns its shapes: each
    // std::unique_ptr<Shape> owns one shape on the heap and deletes it when
    // the vector is destroyed at the end of main. Holding them through a
    // pointer to the base class is what lets one vector hold a Rectangle,
    // a Badge, and a Connector together. std::make_unique<Rectangle>(...)
    // creates the object and passes the arguments to its constructor; the
    // new pointer is a temporary, so push_back moves it into the vector.
    std::vector<std::unique_ptr<Shape>> shapes;
    shapes.push_back(std::make_unique<Rectangle>(Point{0, 0}, 40, 20));
    shapes.push_back(std::make_unique<Badge>(Point{20, 10}, 6, "A&B"));
    shapes.push_back(std::make_unique<Connector>(Point{40, 10}, Point{60, 10}));

    // Draw the same shapes on an SVG canvas. The canvas is a local object;
    // draw_all only borrows it (it takes a Canvas&), and the canvas keeps
    // what was drawn until document() reads it out.
    SvgCanvas svg;
    draw_all(shapes, svg);
    std::cout << "after, SVG:\n" << svg.document();

    // And again on a plain-text canvas: no shape class changes, only the
    // canvas passed in.
    TextCanvas text;
    draw_all(shapes, text);
    std::cout << "after, text:\n" << text.str();
    // [/snippet:usage]
}
