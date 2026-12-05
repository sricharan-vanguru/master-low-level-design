#include "history.hpp"

#include <algorithm>
#include <utility>

// [snippet:history-impl]
// Saves the current document, then empties the redo list: after a new
// change, the old "future" no longer follows from the present. If save()
// or push_back throws, undo_ is unchanged and redo_ has not been cleared.
void History::checkpoint(const Canvas& canvas) {
    undo_.push_back(canvas.save());
    redo_.clear();
}

// Undo takes from undo_ and keeps the replaced state on redo_; redo is the
// same step with the two lists swapped.
bool History::undo(Canvas& canvas) { return step(undo_, redo_, canvas); }

bool History::redo(Canvas& canvas) { return step(redo_, undo_, canvas); }

// Restores the newest snapshot in `from` and keeps the current state in
// `to`. If anything throws, the canvas and both lists are unchanged.
// The order matters: everything that can throw (making room, saving,
// restoring) comes before anything that changes the lists.
bool History::step(std::vector<Canvas::Snapshot>& from, std::vector<Canvas::Snapshot>& to, Canvas& canvas) {
    if (from.empty()) {
        return false;  // nothing to undo (or redo): change nothing
    }
    // If `to` is full, the push_back below would have to allocate, and could
    // throw after the canvas had already been restored. So the allocation is
    // done here, first. std::max<std::size_t>(1, ...) asks for at least one
    // slot when the capacity is 0; the <std::size_t> makes both arguments the
    // same type.
    if (to.size() == to.capacity()) {  // make room, growing by doubling
        to.reserve(std::max<std::size_t>(1, 2 * to.capacity()));  // may throw; nothing has changed yet
    }
    Canvas::Snapshot current = canvas.save();  // may throw; nothing has changed yet
    // from.back() is the newest snapshot. `from` and `to` are different
    // vectors, so reserving `to` above did not disturb it.
    canvas.restore(from.back());               // strong guarantee: all or nothing
    to.push_back(std::move(current));          // no reallocation, and the move cannot throw
    from.pop_back();  // the restored snapshot is now the canvas's state; drop it
    return true;
}

// Adds up shape_count() over every snapshot on both lists. The brace list
// {&undo_, &redo_} holds two pointers, so the outer loop visits each list
// without copying it; *list is the list a pointer points to.
std::size_t History::shapes_held() const {
    std::size_t total = 0;
    for (const auto* list : {&undo_, &redo_}) {
        for (const Canvas::Snapshot& snapshot : *list) {
            total += snapshot.shape_count();
        }
    }
    return total;
}
// [/snippet:history-impl]
