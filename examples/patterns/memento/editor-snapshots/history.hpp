#pragma once

#include <cstddef>
#include <vector>

#include "canvas.hpp"

// [snippet:history]
// The caretaker: keeps snapshots, and never looks inside them.
// It owns two stacks of snapshots, each with its newest at the back:
// undo_ (states to go back to) and redo_ (states that were undone). It
// holds no pointer to a canvas; each call is given one by reference.
class History {
public:
    // Call before each change to the document. Clears the redo list.
    void checkpoint(const Canvas& canvas);

    // Each returns false, and changes nothing, if there is nothing to do.
    // undo restores the newest snapshot on the undo list; redo restores the
    // newest on the redo list. Each keeps the state it replaced on the
    // other list, so the step can be reversed.
    bool undo(Canvas& canvas);
    bool redo(Canvas& canvas);

    std::size_t snapshots() const { return undo_.size() + redo_.size(); }
    std::size_t shapes_held() const;  // shapes copied into all snapshots

private:
    // The shared body of undo and redo: move one step from `from` to `to`.
    // static because it uses only its parameters, never this History's
    // members directly; undo and redo pass the lists in opposite orders.
    static bool step(std::vector<Canvas::Snapshot>& from, std::vector<Canvas::Snapshot>& to, Canvas& canvas);

    std::vector<Canvas::Snapshot> undo_;
    std::vector<Canvas::Snapshot> redo_;
};
// [/snippet:history]
