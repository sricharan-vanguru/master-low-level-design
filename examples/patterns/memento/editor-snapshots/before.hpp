#pragma once

#include <vector>

#include "canvas.hpp"

// [snippet:before]
namespace before {

// A canvas that lets anyone read and replace its shapes, so that a
// history class outside it can save and restore them. The flaw: every
// piece of state the history should save needs its own public getter
// and setter, and the history has to remember to use each one.
class Canvas {
public:
    // Adds a shape and returns the id it was given (1, 2, 3, ...).
    int add(std::string kind, int x, int y);
    void set_background(Colour colour) { background_ = colour; }

    // The two "doors" the history uses. shapes() hands out a read-only
    // reference, so nothing is copied until the history copies it.
    // set_shapes takes the vector by value and moves it in, replacing
    // every shape at once. Being public, it lets any code put in any
    // shapes, even two with the same id.
    const std::vector<Shape>& shapes() const { return shapes_; }
    void set_shapes(std::vector<Shape> shapes) { shapes_ = std::move(shapes); }
    Colour background() const { return background_; }

private:
    std::vector<Shape> shapes_;
    Colour background_ = Colour::white;  // added later; History was not updated
    // The id the next added shape gets. It is private and has no getter,
    // so the history cannot save it even if it wanted to.
    int next_id_ = 1;
};

// Keeps a stack of saved shape lists, newest at the back. It saves only
// what it was written to save: the shapes. The background and next_id_
// are not in a checkpoint, so undo cannot bring them back.
class History {
public:
    // Copies the canvas's current shapes onto the end of the stack.
    void checkpoint(const Canvas& canvas) { saved_.push_back(canvas.shapes()); }
    // Puts the newest saved shapes back into the canvas and forgets them.
    // Returns false, and changes nothing, if nothing was saved.
    bool undo(Canvas& canvas);

private:
    std::vector<std::vector<Shape>> saved_;  // one whole shape list per checkpoint
};

}  // namespace before
// [/snippet:before]
