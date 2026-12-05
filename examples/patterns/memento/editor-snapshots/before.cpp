#include "before.hpp"

#include <utility>

namespace before {

int Canvas::add(std::string kind, int x, int y) {
    const int id = next_id_++;
    shapes_.push_back(Shape{id, std::move(kind), x, y});
    return id;
}

bool History::undo(Canvas& canvas) {
    if (saved_.empty()) {
        return false;
    }
    canvas.set_shapes(std::move(saved_.back()));
    saved_.pop_back();
    return true;
}

}  // namespace before
