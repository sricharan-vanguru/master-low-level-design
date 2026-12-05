#include "canvas.hpp"
#include "counting_new.hpp"
#include "drawable.hpp"
#include "drawable_ref.hpp"
#include "scene.hpp"
#include "shapes.hpp"
#include "small_drawable.hpp"

#include <cstddef>
#include <iomanip>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace drawing;

namespace {

// Runs make() and returns how many heap allocations it made.
template <typename Make>
std::size_t allocations_in(Make make) {
    const heap::AllocationCounter counter;
    make();
    return counter.count();
}

template <typename Cell>
void row(const std::string& what, const Cell& owning, const Cell& small, const Cell& view) {
    std::cout << std::left << std::setw(22) << what << std::right << std::setw(9) << owning
              << std::setw(15) << small << std::setw(13) << view << '\n';
}

}  // namespace

int main() {
    // [snippet:main]
    // Different shapes, held by value in one vector.
    std::vector<Drawable> scene;
    scene.reserve(3);  // room for three, so adding them never reallocates
    // emplace_back builds each Drawable in the vector from the shape given:
    // the Drawable's template constructor moves the temporary shape into a
    // new Model on the heap. No make_unique or pointer in sight.
    scene.emplace_back(Circle{2});
    scene.emplace_back(Rectangle{3, 4});
    // A Path called "triangle" through (0, 0), (4, 0), and (0, 3).
    scene.emplace_back(Path("triangle", {{0, 0}, {4, 0}, {0, 3}}));

    // Each draw goes to the right shape's draw, through the hidden Model.
    Canvas canvas;
    for (const Drawable& shape : scene) shape.draw(canvas);
    draw_framed(scene[1], canvas);           // a view of a Drawable
    draw_framed(Circle{0.5}, canvas);        // a view of a temporary, alive for the call
    for (const std::string& command : canvas.commands()) std::cout << command << '\n';
    // std::fixed with std::setprecision(2) prints two decimal places;
    // std::defaultfloat switches back to the normal format afterwards.
    // total_area takes a span, and the vector converts to one.
    std::cout << "total area: " << std::fixed << std::setprecision(2) << total_area(scene)
              << std::defaultfloat << '\n';

    // A copy is a separate value: changing the original leaves it alone.
    // Copying the vector copies each Drawable, and so clones each shape.
    const std::vector<Drawable> saved = scene;
    // The Rectangle becomes a temporary Drawable, which is then moved into
    // scene[0]; the old circle in scene[0] is destroyed. saved[0] keeps its
    // own copy of the circle.
    scene[0] = Rectangle{1, 1};
    std::cout << "area of scene[0]: " << scene[0].area() << ", of the saved copy: "
              << std::fixed << std::setprecision(2) << saved[0].area() << std::defaultfloat
              << '\n';
    // [/snippet:main]

    // [snippet:allocations]
    // Prints a table of heap allocations: one row per operation, one
    // column per wrapper. Two helpers, defined above main, do the work:
    // allocations_in(make) runs the lambda `make` and returns how many
    // times the global operator new was called while it ran, and row
    // prints one line of the table. Each lambda captures by reference
    // ([&]), builds one wrapper `d`, and calls area so that it is used;
    // `(void)` throws away the [[nodiscard]] result on purpose.
    const Circle circle{1};
    const Path square("square", {{0, 0}, {1, 0}, {1, 1}, {0, 1}});
    std::cout << "\n";
    row("heap allocations", std::string("Drawable"), std::string("SmallDrawable"),
        std::string("DrawableRef"));
    row("make from a Circle",
        allocations_in([&] { const Drawable d(circle); (void)d.area(); }),
        allocations_in([&] { const SmallDrawable d(circle); (void)d.area(); }),
        allocations_in([&] { const DrawableRef d(circle); (void)d.area(); }));
    row("make from a Path",
        allocations_in([&] { const Drawable d(square); (void)d.area(); }),
        allocations_in([&] { const SmallDrawable d(square); (void)d.area(); }),
        allocations_in([&] { const DrawableRef d(square); (void)d.area(); }));

    // Made outside the counted lambdas, so that only the copy is counted.
    const Drawable owning_circle(circle);
    const SmallDrawable small_circle(circle);
    const DrawableRef view_circle(circle);
    row("copy, Circle inside",
        allocations_in([&] { const Drawable d(owning_circle); (void)d.area(); }),
        allocations_in([&] { const SmallDrawable d(small_circle); (void)d.area(); }),
        allocations_in([&] { const DrawableRef d(view_circle); (void)d.area(); }));

    // Not const, because they are moved from. Path does not fit the buffer,
    // so both owning forms hold it on the heap, and a move passes a pointer.
    Drawable owning_square(square);
    SmallDrawable small_square(square);
    DrawableRef view_square(square);  // "moving" a view just copies its pointers
    row("move, Path inside",
        allocations_in([&] { const Drawable d(std::move(owning_square)); (void)d.area(); }),
        allocations_in([&] { const SmallDrawable d(std::move(small_square)); (void)d.area(); }),
        allocations_in([&] { const DrawableRef d(std::move(view_square)); (void)d.area(); }));

    // Which shapes SmallDrawable keeps in place, from its own rule.
    std::cout << "\nin SmallDrawable's buffer: Circle "
              << (SmallDrawable::stores_in_place<Circle> ? "yes" : "no") << ", Rectangle "
              << (SmallDrawable::stores_in_place<Rectangle> ? "yes" : "no") << ", Path "
              << (SmallDrawable::stores_in_place<Path> ? "yes" : "no") << '\n';
    // [/snippet:allocations]
}
