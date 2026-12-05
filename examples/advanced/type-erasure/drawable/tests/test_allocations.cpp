#include "counting_new.hpp"
#include "drawable.hpp"
#include "drawable_ref.hpp"
#include "shapes.hpp"
#include "small_drawable.hpp"

#include <lld_test.hpp>

#include <cstddef>
#include <utility>
#include <vector>

using namespace drawing;

// [snippet:allocation-tests]
// LLD_TEST(name) defines one test, and LLD_CHECK_EQ(actual, expected)
// records a failure, printing both values, if they differ (from the
// site's test header, lld_test.hpp). heap::AllocationCounter counts calls
// to the global operator new from the moment it is created; count()
// gives the number so far. Each test makes its shapes first, so only
// the wrappers' own allocations are counted.

// Drawable: one Model allocated for a, one for the copy b, none for the move.
LLD_TEST(drawable_allocates_once_per_shape_and_per_copy) {
    const Circle circle{1};
    heap::AllocationCounter counter;
    Drawable a = circle;              // allocates a Model<Circle>
    const Drawable b = a;             // clone: allocates a second Model
    const Drawable c = std::move(a);  // takes a's pointer: no allocation
    LLD_CHECK_EQ(counter.count(), std::size_t{2});  // a and b; the move took a's
    LLD_CHECK_EQ(b.area(), c.area());
}

// SmallDrawable with small shapes: making, copying, moving, and both kinds
// of assignment all stay in the buffers, so nothing is allocated.
LLD_TEST(small_shapes_stay_in_the_small_drawable) {
    const Circle circle{1};
    const Rectangle rectangle{2, 3};
    heap::AllocationCounter counter;
    SmallDrawable a = circle;        // the circle is copied into a's buffer
    SmallDrawable b = a;             // copied into b's buffer
    SmallDrawable c = std::move(a);  // moved into c's buffer; a is now empty
    b = rectangle;  // becomes a temporary SmallDrawable, which is moved in
    c = b;          // copy assignment: c now holds a 2 by 3 rectangle
    LLD_CHECK_EQ(counter.count(), std::size_t{0});
    LLD_CHECK_EQ(c.area(), 6.0);
}

// A Path is too big for the buffer: making one allocates, moving does not.
LLD_TEST(large_shapes_go_on_the_heap_and_moves_do_not_copy_them) {
    const Path path("p", {{0, 0}, {1, 0}, {1, 1}});
    heap::AllocationCounter made;
    SmallDrawable a = path;
    LLD_CHECK_EQ(made.count(), std::size_t{2});  // the Path, and its vector of points
    heap::AllocationCounter moved;  // a second counter, for the move alone
    const SmallDrawable b = std::move(a);
    LLD_CHECK_EQ(moved.count(), std::size_t{0});  // only the pointer moved
    LLD_CHECK_EQ(b.area(), 0.5);  // a right triangle with sides 1 and 1
}

// A view of the Path, and a copy of the view: three pointers each, no heap.
LLD_TEST(a_view_never_allocates) {
    const Path path("p", {{0, 0}, {1, 0}, {1, 1}});
    heap::AllocationCounter counter;
    const DrawableRef a = path;
    const DrawableRef b = a;
    LLD_CHECK_EQ(b.area(), 0.5);
    LLD_CHECK_EQ(counter.count(), std::size_t{0});
}
// [/snippet:allocation-tests]
