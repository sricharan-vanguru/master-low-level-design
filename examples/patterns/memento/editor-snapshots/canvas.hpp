#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

enum class Colour { white, blue };

struct Shape {
    int id = 0;
    std::string kind;
    int x = 0;
    int y = 0;
    bool operator==(const Shape&) const = default;
};

// [snippet:canvas]
// The originator: a drawing made of shapes. It owns two kinds of state.
// The document (shapes, background, id counter) is what undo covers. The
// view (selection, zoom) is how the user is looking at it, and is never
// undone. save() and restore() are the only way in or out of a snapshot.
class Canvas {
public:
    // A forward declaration: it tells the compiler "a class called
    // Canvas::Snapshot exists" before its body is written (below Canvas),
    // so that save() and restore() can already name it.
    class Snapshot;  // the memento: only Canvas can see inside

    // The document: these changes can be undone.
    int add(std::string kind, int x, int y);  // returns the new shape's id
    void move(int id, int dx, int dy);        // throws std::out_of_range
    void remove(int id);                      // throws std::out_of_range
    void set_background(Colour colour);

    // The view: these are not part of the document, and are not undone.
    void select(int id);  // throws std::out_of_range
    void set_zoom(int percent);

    // Read-only access. shapes() returns a const reference, so callers can
    // look at the shapes without copying them, and cannot change them.
    const std::vector<Shape>& shapes() const { return document_.shapes; }
    Colour background() const { return document_.background; }
    // An empty optional means "nothing is selected".
    std::optional<int> selected() const { return selected_; }
    int zoom() const { return zoom_; }

    // Makes a snapshot holding a full copy of the document. const: saving
    // does not change the canvas.
    Snapshot save() const;
    // Replaces the document with a copy of the one in `snapshot`. Either it
    // all happens or, if copying throws, nothing changes. The view is kept,
    // except that a selection whose shape is gone is cleared.
    void restore(const Snapshot& snapshot);

private:
    // Everything undo covers, in one struct. Saving copies the whole
    // struct, so a field added here later is saved and restored with no
    // other change. It is private: code outside Canvas cannot name it.
    struct Document {
        std::vector<Shape> shapes;
        Colour background = Colour::white;
        int next_id = 1;  // always greater than every id in shapes
    };

    // Returns a reference to the shape with this id, so move() can change
    // it in place.
    Shape& find(int id);  // throws std::out_of_range

    Document document_;
    std::optional<int> selected_;  // view state: the selected shape's id, if any
    int zoom_ = 100;               // view state, in percent
};

// The memento itself: a value that holds a copy of a Document. Outside
// code (the History) can store, copy, move, and hand it back, but cannot
// make one or look inside, because the constructor and the data are
// private. A nested class may use Canvas's private type Document, since it
// is a member of Canvas. The reverse is not automatic, so `friend class
// Canvas` lets Canvas call the private constructor and read document_.
// There is no default constructor, so every Snapshot came from save() or
// is a copy of one. The compiler-written copy and move operations are kept.
class Canvas::Snapshot {
public:
    // A harmless fact about the snapshot (for an undo menu, say) that
    // does not expose the document itself.
    std::size_t shape_count() const { return document_.shapes.size(); }

private:
    friend class Canvas;
    // explicit: a Document never turns into a Snapshot by accident. The
    // parameter is a copy made by the caller; std::move then hands its
    // contents to the member instead of copying a second time.
    explicit Snapshot(Document document) : document_{std::move(document)} {}

    Document document_;  // a copy, not a pointer: valid however the canvas changes
};
// [/snippet:canvas]
