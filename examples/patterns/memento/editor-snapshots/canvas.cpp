#include "canvas.hpp"

#include <algorithm>
#include <stdexcept>
#include <type_traits>
#include <utility>

int Canvas::add(std::string kind, int x, int y) {
    const int id = document_.next_id++;
    document_.shapes.push_back(Shape{id, std::move(kind), x, y});
    return id;
}

void Canvas::move(int id, int dx, int dy) {
    Shape& shape = find(id);
    shape.x += dx;
    shape.y += dy;
}

void Canvas::remove(int id) {
    find(id);  // throws if there is no such shape
    std::erase_if(document_.shapes, [id](const Shape& shape) { return shape.id == id; });
    if (selected_ == id) {
        selected_.reset();
    }
}

void Canvas::set_background(Colour colour) { document_.background = colour; }

void Canvas::select(int id) {
    find(id);
    selected_ = id;
}

void Canvas::set_zoom(int percent) { zoom_ = percent; }

Shape& Canvas::find(int id) {
    const auto found =
        std::ranges::find_if(document_.shapes, [id](const Shape& shape) { return shape.id == id; });
    if (found == document_.shapes.end()) {
        throw std::out_of_range("no shape with id " + std::to_string(id));
    }
    return *found;
}

// [snippet:canvas-impl]
// Snapshot{document_} calls the private constructor (Canvas is a friend),
// which copies the whole document: every shape, the background, and the
// id counter. The canvas itself is not changed.
Canvas::Snapshot Canvas::save() const { return Snapshot{document_}; }

// Two steps, so that a failure cannot leave the canvas half restored:
// 1. copy the snapshot's document into a local variable (this can throw,
//    for example std::bad_alloc, but document_ has not been touched);
// 2. move the copy into document_, which cannot throw.
// The snapshot is passed by const reference and is not changed, so it can
// be restored again later.
void Canvas::restore(const Snapshot& snapshot) {
    // Checked when compiling: moving a Document can never throw. If a
    // field is added whose move might throw, the build fails here instead
    // of step 2 silently losing its guarantee.
    static_assert(std::is_nothrow_move_assignable_v<Document>);

    // Reading snapshot.document_, a private member, is allowed because
    // Snapshot declared Canvas its friend.
    Document copy = snapshot.document_;  // may throw; nothing has changed yet
    // std::move lets document_ take over the copy's vector storage instead
    // of copying it again. `copy` is not used after this.
    document_ = std::move(copy);         // cannot throw
    // The view is not restored, but it must still make sense.
    // Read left to right: if a shape is selected, and none of the restored
    // shapes has that id, then forget the selection. `&&` stops early when
    // nothing is selected, so *selected_ (the int inside the optional) is
    // only read when there is one. [this] lets the lambda read selected_.
    if (selected_ && std::ranges::none_of(document_.shapes, [this](const Shape& s) { return s.id == *selected_; })) {
        selected_.reset();
    }
}
// [/snippet:canvas-impl]
