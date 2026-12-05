#include "before.hpp"

#include <stdexcept>
#include <utility>

namespace before {

Editor::Editor(std::string text, std::size_t history_limit)
    : buffer_{std::move(text)}, limit_{history_limit} {
    if (limit_ == 0) {
        throw std::invalid_argument{"the history must keep at least one step"};
    }
}

// [snippet:before-impl]
// Copy first, edit second, save third. The copy is taken before the edit,
// because afterwards the old text is gone. It is saved only after the edit
// succeeded, so a refused edit leaves no snapshot behind.
void Editor::insert(std::size_t pos, std::string_view text) {
    std::string before_edit = buffer_.text();  // a copy of the whole text
    buffer_.insert(pos, text);                 // if this throws, nothing is saved
    // std::move hands the copy's characters to remember instead of copying
    // them a second time; before_edit is not used again.
    remember(std::move(before_edit));
}

// The same three steps. TextBuffer::erase returns the removed characters,
// but this editor does not need them: the whole old text is in the copy.
void Editor::erase(std::size_t pos, std::size_t count) {
    std::string before_edit = buffer_.text();
    buffer_.erase(pos, count);
    remember(std::move(before_edit));
}

// Puts the newest saved copy back as the text, and forgets that copy.
bool Editor::undo() {
    if (snapshots_.empty()) {
        return false;  // no saved copy: nothing to undo
    }
    // Build a new TextBuffer from the newest copy, moving the string out of
    // the deque rather than copying it, and replace the current buffer
    // with it. The old current text is destroyed.
    buffer_ = TextBuffer{std::move(snapshots_.back())};
    // The back element is now a moved-from (emptied) string; remove it.
    snapshots_.pop_back();
    return true;
}
// [/snippet:before-impl]

void Editor::remember(std::string snapshot) {
    snapshots_.push_back(std::move(snapshot));
    if (snapshots_.size() > limit_) {
        snapshots_.pop_front();
    }
}

std::size_t Editor::saved_characters() const {
    std::size_t total = 0;
    for (const std::string& snapshot : snapshots_) {
        total += snapshot.size();
    }
    return total;
}

}  // namespace before
