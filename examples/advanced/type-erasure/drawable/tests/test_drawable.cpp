#include "canvas.hpp"
#include "drawable.hpp"
#include "drawable_ref.hpp"
#include "scene.hpp"
#include "shape_concept.hpp"
#include "shapes.hpp"
#include "small_drawable.hpp"

#include <lld_test.hpp>

#include <any>
#include <concepts>
#include <cstddef>
#include <functional>
#include <numbers>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace drawing;

namespace {

std::string drawn(const auto& shape) {
    Canvas canvas;
    shape.draw(canvas);
    return canvas.commands().at(0);
}

// A shape whose copy can be made to fail, for the exception-safety tests.
// Its move cannot throw, so SmallDrawable stores it in place.
struct Fragile {
    static inline bool fail_copies = false;
    int id = 0;

    explicit Fragile(int i) : id(i) {}
    Fragile(const Fragile& other) : id(other.id) {
        if (fail_copies) throw std::runtime_error("copy failed");
    }
    Fragile(Fragile&&) noexcept = default;
    Fragile& operator=(const Fragile&) = default;
    Fragile& operator=(Fragile&&) noexcept = default;
    ~Fragile() = default;

    void draw(Canvas& canvas) const { canvas.add("fragile " + std::to_string(id)); }
    [[nodiscard]] double area() const { return 0; }
};

// Counts how many are alive, to check that every stored shape is destroyed
// exactly once. Padding makes a big one that does not fit the buffer.
template <std::size_t Padding>
struct Counted {
    static inline int alive = 0;
    char padding[Padding] = {};

    Counted() { ++alive; }
    Counted(const Counted&) { ++alive; }
    Counted(Counted&&) noexcept { ++alive; }
    Counted& operator=(const Counted&) = default;
    Counted& operator=(Counted&&) noexcept = default;
    ~Counted() { --alive; }

    void draw(Canvas& canvas) const { canvas.add("counted"); }
    [[nodiscard]] double area() const { return 0; }
};

// Small, but its move may throw: it must go on the heap.
struct SlowMove {
    SlowMove() = default;
    SlowMove(const SlowMove&) = default;
    SlowMove(SlowMove&&) noexcept(false) {}
    void draw(Canvas& canvas) const { canvas.add("slow"); }
    [[nodiscard]] double area() const { return 0; }
};

}  // namespace

// [snippet:concept-checks]
// Compile-time checks: static_assert stops the build if its condition is
// false, so these are proved by the build itself, before any test runs.
// std::constructible_from<A, B> asks "can an A be made from a B?".
static_assert(ShapeLike<Circle> && ShapeLike<Rectangle> && ShapeLike<Path>);
static_assert(!ShapeLike<int> && !ShapeLike<std::string>);
static_assert(std::constructible_from<Drawable, Circle>);
static_assert(!std::constructible_from<Drawable, int>);
// The owning wrappers refuse a view, and every wrapper is itself a shape.
static_assert(!std::constructible_from<Drawable, DrawableRef>);
static_assert(!std::constructible_from<SmallDrawable, DrawableRef>);
static_assert(ShapeLike<Drawable> && ShapeLike<SmallDrawable> && ShapeLike<DrawableRef>);
// Both owning wrappers promise that moving them cannot throw.
static_assert(std::is_nothrow_move_constructible_v<Drawable>);
static_assert(std::is_nothrow_move_constructible_v<SmallDrawable>);

// Where SmallDrawable keeps each shape. SlowMove is a test shape (defined
// above, not shown) that is small but whose move is not noexcept.
static_assert(SmallDrawable::stores_in_place<Circle>);
static_assert(SmallDrawable::stores_in_place<Rectangle>);
static_assert(!SmallDrawable::stores_in_place<Path>);      // too big
static_assert(!SmallDrawable::stores_in_place<SlowMove>);  // small, but its move may throw
// [/snippet:concept-checks]

// [snippet:value-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) records one,
// printing both values, if they differ. They come from lld_test.hpp.
// drawn(shape), a helper defined above (not shown), draws a shape on a
// fresh Canvas and returns the first command it recorded, such as
// "circle radius 2".

// Changing the original after a copy leaves the copy as it was.
LLD_TEST(a_copy_of_a_drawable_is_a_separate_value) {
    Drawable original = Circle{2};
    const Drawable copy = original;
    original = Rectangle{1, 1};
    LLD_CHECK_EQ(drawn(original), std::string("rectangle 1 by 1"));
    LLD_CHECK_EQ(drawn(copy), std::string("circle radius 2"));
}

LLD_TEST(one_vector_holds_different_shapes) {
    std::vector<Drawable> shapes;
    shapes.emplace_back(Circle{1});
    shapes.emplace_back(Rectangle{2, 3});
    shapes.emplace_back(Path("t", {{0, 0}, {4, 0}, {0, 3}}));
    // pi for the unit circle, 6 for the rectangle, 6 for the triangle.
    // Floating-point sums may be off in the last digits, so the check
    // allows a tiny distance (1e-9) instead of testing ==.
    const double expected = std::numbers::pi + 6 + 6;
    LLD_CHECK(total_area(shapes) > expected - 1e-9 && total_area(shapes) < expected + 1e-9);
}

// After a move, `a` is empty. Copying it gives another empty Drawable, and
// assigning a new shape makes it usable again. Drawing it while empty
// would be undefined behaviour, so the test never does.
LLD_TEST(a_moved_from_drawable_can_be_assigned_and_copied) {
    Drawable a = Circle{1};
    const Drawable b = std::move(a);
    const Drawable empty_copy = a;  // NOLINT: copying the moved-from value is allowed
    a = Rectangle{2, 2};
    LLD_CHECK_EQ(a.area(), 4.0);
    LLD_CHECK_EQ(drawn(b), std::string("circle radius 1"));
}
// [/snippet:value-tests]

// [snippet:small-tests]
// Moves and assignments with both kinds of storage, including a = a.
LLD_TEST(small_drawable_moves_shapes_in_place_and_on_the_heap) {
    SmallDrawable in_place = Circle{3};                                  // in the buffer
    SmallDrawable on_heap = Path("p", {{0, 0}, {2, 0}, {2, 2}, {0, 2}});  // a 2 by 2 square
    SmallDrawable a = std::move(in_place);  // the circle is moved buffer to buffer
    SmallDrawable b = std::move(on_heap);   // only the pointer to the Path moves
    LLD_CHECK_EQ(drawn(a), std::string("circle radius 3"));
    LLD_CHECK_EQ(b.area(), 4.0);
    in_place = Rectangle{1, 2};  // a moved-from object can be assigned
    on_heap = std::move(a);  // on_heap, empty after its move, now takes the circle
    LLD_CHECK_EQ(in_place.area(), 2.0);
    LLD_CHECK_EQ(drawn(on_heap), std::string("circle radius 3"));
    // `same` is another name for on_heap, so the next line assigns the
    // object to itself: the case the `this != &other` test is there for.
    SmallDrawable& same = on_heap;
    on_heap = same;  // assigning an object to itself must leave it intact
    LLD_CHECK_EQ(drawn(on_heap), std::string("circle radius 3"));
}

// A smoke test: 20 shapes, alternating a circle (in place) and a Path (on
// the heap), make the vector grow and move its elements several times.
// The total proves every shape survived the moves. Expected: ten unit
// circles (10 pi) and ten triangles of area 0.5.
LLD_TEST(small_drawables_grow_in_a_vector) {
    std::vector<SmallDrawable> shapes;
    for (int i = 0; i < 20; ++i) {
        if (i % 2 == 0) {
            shapes.emplace_back(Circle{1});
        } else {
            shapes.emplace_back(Path("p", {{0, 0}, {1, 0}, {1, 1}}));
        }
    }
    double total = 0;
    for (const SmallDrawable& shape : shapes) total += shape.area();
    const double expected = 10 * std::numbers::pi + 10 * 0.5;
    LLD_CHECK(total > expected - 1e-9 && total < expected + 1e-9);
}

// Counted<N> (defined above, not shown) is a shape that adds 1 to a
// counter in every constructor and takes 1 away in its destructor, so
// `alive` is the number that exist right now. N bytes of padding set its
// size: 8 fits the buffer, 64 does not. A missed destroy leaves the count
// too high; a double destroy makes it too low.
LLD_TEST(every_stored_shape_is_destroyed_exactly_once) {
    using Small = Counted<8>;
    using Big = Counted<64>;
    static_assert(SmallDrawable::stores_in_place<Small> && !SmallDrawable::stores_in_place<Big>);
    {  // an inner scope: a, b, c, and d are destroyed at its closing brace
        SmallDrawable a = Small{};  // the temporary Small is moved in and dies
        SmallDrawable b = Big{};    // a new heap Big is built from the temporary
        SmallDrawable c = std::move(a);  // a Small moves in place
        SmallDrawable d = std::move(b);  // only a Big's pointer moves
        a = d;                           // a copy of the Big
        b = c;                           // a copy of the Small
        c = std::move(a);                // c's Small is destroyed; c takes a's Big
        LLD_CHECK_EQ(Small::alive, 1);   // in b
        LLD_CHECK_EQ(Big::alive, 2);     // in c and d
    }
    // Every shape is gone once the four wrappers are destroyed.
    LLD_CHECK_EQ(Small::alive, 0);
    LLD_CHECK_EQ(Big::alive, 0);
}
// [/snippet:small-tests]

// [snippet:exception-tests]
// A failed copy leaves both objects as they were: the strong guarantee.
// Fragile (defined above, not shown) is a shape whose copy constructor
// throws std::runtime_error while Fragile::fail_copies is true. Its move
// never throws, so SmallDrawable keeps it in place. LLD_CHECK_THROWS(
// expression, type) fails unless the expression throws that type.
LLD_TEST(a_failed_copy_assignment_changes_nothing) {
    SmallDrawable source = Fragile{7};
    SmallDrawable target = Circle{1};
    Drawable owning_source = Fragile{8};
    Drawable owning_target = Circle{2};
    Fragile::fail_copies = true;  // from here on, copying a Fragile throws
    // Each assignment must copy the Fragile, so each one throws.
    LLD_CHECK_THROWS(target = source, std::runtime_error);
    LLD_CHECK_THROWS(owning_target = owning_source, std::runtime_error);
    Fragile::fail_copies = false;  // back to normal for the rest of the tests
    // The targets still hold their circles, and the sources their Fragiles.
    LLD_CHECK_EQ(drawn(target), std::string("circle radius 1"));
    LLD_CHECK_EQ(drawn(source), std::string("fragile 7"));
    LLD_CHECK_EQ(drawn(owning_target), std::string("circle radius 2"));
    LLD_CHECK_EQ(drawn(owning_source), std::string("fragile 8"));
}
// [/snippet:exception-tests]

// [snippet:view-tests]
// The view holds the rectangle's address, so a later change shows through.
LLD_TEST(a_view_sees_the_object_itself_not_a_copy) {
    Rectangle rectangle{1, 1};
    const DrawableRef view = rectangle;
    rectangle.width = 5;  // changes the rectangle, not the view
    LLD_CHECK_EQ(view.area(), 5.0);
}

// draw_framed's DrawableRef parameter accepts an owning Drawable and a
// plain temporary Rectangle alike. The temporary lives until the end of
// the full expression, so it is alive for the whole call.
LLD_TEST(draw_framed_takes_any_shape) {
    Canvas canvas;
    const Drawable owning = Circle{1};
    draw_framed(owning, canvas);           // a view of a Drawable, which is itself a shape
    draw_framed(Rectangle{2, 3}, canvas);  // a view of a temporary
    const std::vector<std::string> expected{"frame begin", "circle radius 1",    "frame end",
                                            "frame begin", "rectangle 2 by 3", "frame end"};
    LLD_CHECK(canvas.commands() == expected);
}
// [/snippet:view-tests]

// [snippet:standard-tests]
// std::function erases everything about a callable except one call.
// std::function<void(Canvas&)> holds anything that can be called with a
// Canvas& and returns nothing. Each lambda below keeps its own shape:
// `[shape = Circle{1}]` makes a member of the lambda called shape and
// starts it as Circle{1} (an init-capture). The two lambdas have different
// types, but both fit in the same vector.
LLD_TEST(std_function_erases_one_operation) {
    std::vector<std::function<void(Canvas&)>> drawers;
    drawers.emplace_back([shape = Circle{1}](Canvas& c) { shape.draw(c); });
    drawers.emplace_back([shape = Rectangle{2, 2}](Canvas& c) { shape.draw(c); });
    Canvas canvas;
    for (const auto& draw : drawers) draw(canvas);
    LLD_CHECK_EQ(canvas.commands().size(), std::size_t{2});
    // There is no way to ask these for an area: only the call survived.
}

// std::any erases everything: it keeps any copyable value, but offers no
// operation on it until the exact type is named again.
// std::any_cast has two forms. Given a pointer (&thing), it returns a
// pointer to the value, or nullptr if the type is wrong. Given the any
// itself, it returns the value (or a reference, with Circle&), and throws
// std::bad_any_cast if the type is wrong. LLD_CHECK_THROWS(expression,
// type) fails unless the expression throws that type.
LLD_TEST(std_any_needs_the_exact_type_back) {
    std::any thing = Circle{2};
    LLD_CHECK(std::any_cast<Circle>(&thing) != nullptr);     // right type: a pointer
    LLD_CHECK(std::any_cast<Rectangle>(&thing) == nullptr);  // wrong type: null
    LLD_CHECK_THROWS(std::any_cast<Rectangle>(thing), std::bad_any_cast);
    LLD_CHECK_EQ(std::any_cast<Circle&>(thing).radius, 2.0);  // a reference into the any
}
// [/snippet:standard-tests]
