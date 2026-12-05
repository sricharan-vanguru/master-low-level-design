#include <cstddef>
#include <stdexcept>
#include <type_traits>

#include "before.hpp"
#include "canvas.hpp"
#include "history.hpp"
#include "lld_test.hpp"

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false. They come from the site's small test header,
// lld_test.hpp.
// This test pins down the flaw: the history saved only the shapes, so
// undoing a background change "succeeds" (returns true) but leaves the
// background blue.
LLD_TEST(before_history_only_restores_what_it_was_told_about) {
    before::Canvas canvas;
    before::History history;
    history.checkpoint(canvas);
    canvas.set_background(Colour::blue);
    LLD_CHECK(history.undo(canvas));
    LLD_CHECK(canvas.background() == Colour::blue);  // not undone
}
// [/snippet:before-tests]

// [snippet:tests]
// LLD_CHECK_EQ(actual, expected) fails, and prints both values, unless they
// are equal. LLD_CHECK_THROWS(expression, type) fails unless the expression
// throws that type of exception. Both come from lld_test.hpp.
//
// These three are checked by the compiler, not at run time. A snapshot can
// be copied (a history may keep copies); it cannot be made from nothing,
// only by Canvas::save; and moving one cannot throw, which History::step
// relies on for its final push_back.
static_assert(std::is_copy_constructible_v<Canvas::Snapshot>);
static_assert(!std::is_default_constructible_v<Canvas::Snapshot>);
static_assert(std::is_nothrow_move_constructible_v<Canvas::Snapshot>);

// Save with one circle at (1, 2), then change three things: move it, turn
// the background blue, add a square. One restore undoes all three.
LLD_TEST(restoring_a_snapshot_brings_back_the_whole_document) {
    Canvas canvas;
    const int id = canvas.add("circle", 1, 2);
    const Canvas::Snapshot saved = canvas.save();
    canvas.move(id, 10, 10);
    canvas.set_background(Colour::blue);
    canvas.add("square", 0, 0);
    canvas.restore(saved);
    LLD_CHECK_EQ(canvas.shapes().size(), std::size_t{1});
    LLD_CHECK_EQ(canvas.shapes()[0].x, 1);
    LLD_CHECK(canvas.background() == Colour::white);
}

// The snapshot is taken before any shape exists, so it holds next_id = 1.
// Restoring it resets the counter too, and the next shape gets id 1 again.
LLD_TEST(the_id_counter_is_part_of_the_snapshot) {
    Canvas canvas;
    const Canvas::Snapshot empty = canvas.save();
    const int first = canvas.add("circle", 0, 0);
    canvas.restore(empty);
    const int second = canvas.add("square", 0, 0);
    LLD_CHECK_EQ(first, 1);
    LLD_CHECK_EQ(second, 1);  // the id was freed with the shape, so reusing it is safe
}

// Adds and selects a shape, and zooms, after the checkpoint. Undo removes
// the shape; the zoom (view state) stays at 200, and the selection, which
// would now name a missing shape, is cleared.
LLD_TEST(the_view_is_not_undone_but_stays_valid) {
    Canvas canvas;
    History history;
    history.checkpoint(canvas);
    const int id = canvas.add("circle", 0, 0);
    canvas.select(id);
    canvas.set_zoom(200);
    LLD_CHECK(history.undo(canvas));
    LLD_CHECK_EQ(canvas.zoom(), 200);
    LLD_CHECK(!canvas.selected().has_value());  // the selected shape is gone
}

// One change, then: undo works once, a second undo has nothing to do and
// returns false; redo works once, a second redo returns false.
LLD_TEST(undo_and_redo_walk_back_and_forward) {
    Canvas canvas;
    History history;
    history.checkpoint(canvas);
    canvas.add("circle", 0, 0);
    LLD_CHECK(history.undo(canvas));
    LLD_CHECK(canvas.shapes().empty());
    LLD_CHECK(!history.undo(canvas));
    LLD_CHECK(history.redo(canvas));
    LLD_CHECK_EQ(canvas.shapes().size(), std::size_t{1});
    LLD_CHECK(!history.redo(canvas));
}

// After an undo there is something to redo, but a new checkpoint (made
// before a new change) throws that redo state away.
LLD_TEST(a_new_change_clears_redo) {
    Canvas canvas;
    History history;
    history.checkpoint(canvas);
    canvas.add("circle", 0, 0);
    history.undo(canvas);
    history.checkpoint(canvas);
    canvas.set_background(Colour::blue);
    LLD_CHECK(!history.redo(canvas));
}

// No shape has id 7 on an empty canvas, so each call must throw
// std::out_of_range rather than quietly do nothing.
LLD_TEST(a_missing_shape_is_refused) {
    Canvas canvas;
    LLD_CHECK_THROWS(canvas.move(7, 1, 1), std::out_of_range);
    LLD_CHECK_THROWS(canvas.remove(7), std::out_of_range);
    LLD_CHECK_THROWS(canvas.select(7), std::out_of_range);
}
// [/snippet:tests]
