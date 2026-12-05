#include <iostream>

#include "before.hpp"
#include "canvas.hpp"
#include "history.hpp"

namespace {
const char* name(Colour colour) { return colour == Colour::white ? "white" : "blue"; }

void show(const char* label, const Canvas& canvas) {
    std::cout << label << ':';
    for (const Shape& shape : canvas.shapes()) {
        std::cout << ' ' << shape.kind << '#' << shape.id << " at (" << shape.x << ',' << shape.y << ')';
    }
    std::cout << "; " << name(canvas.background()) << "; zoom " << canvas.zoom() << '\n';
}
}  // namespace

int main() {
    // [snippet:before-usage]
    // The same edits as the real editor would make: checkpoint, then change.
    before::Canvas old_canvas;
    before::History old_history;
    old_history.checkpoint(old_canvas);  // saves the (empty) shape list
    old_canvas.add("circle", 10, 10);
    old_history.checkpoint(old_canvas);  // saves [circle]; the background is not saved
    old_canvas.set_background(Colour::blue);
    // Restores [circle], which the canvas already has. The background was
    // never in the checkpoint, so it stays blue: the undo did nothing useful.
    old_history.undo(old_canvas);  // should undo the background change
    std::cout << "before: undo left the background " << name(old_canvas.background()) << '\n';
    // [/snippet:before-usage]

    // [snippet:usage]
    Canvas canvas;
    History history;

    // The rule for the editor code: call checkpoint just BEFORE each
    // change to the document, so the snapshot holds the state that the
    // change is about to replace. Four changes, four checkpoints.
    history.checkpoint(canvas);                     // snapshot 1: no shapes
    const int circle = canvas.add("circle", 10, 10);  // the circle gets id 1
    history.checkpoint(canvas);                     // snapshot 2: the circle
    canvas.add("square", 40, 10);                   // id 2
    history.checkpoint(canvas);                     // snapshot 3: circle and square
    canvas.move(circle, 5, 20);                     // the circle goes to (15, 30)
    history.checkpoint(canvas);                     // snapshot 4: moved circle, white
    canvas.set_background(Colour::blue);
    canvas.set_zoom(150);  // view only: no checkpoint
    show("edited", canvas);

    // Each undo puts back the newest snapshot (first 4, then 3), and keeps
    // the state it replaced on the redo list. redo then steps forward one.
    // The bool results say whether there was anything to do; this demo
    // knows there was, so it ignores them.
    history.undo(canvas);  // back to snapshot 4: white again
    show("undo", canvas);
    history.undo(canvas);  // back to snapshot 3: the circle at (10, 10)
    show("undo", canvas);
    history.redo(canvas);  // forward again: the circle at (15, 30), still white
    show("redo", canvas);
    // snapshots(): 3 on the undo list + 1 on the redo list.
    std::cout << "history: " << history.snapshots() << " snapshots holding " << history.shapes_held()
              << " shape copies\n";
    // [/snippet:usage]
}
