#include "editor.hpp"

#include <stdexcept>
#include <utility>

Editor::Editor(std::string text, std::size_t history_limit)
    : buffer_{std::move(text)}, limit_{history_limit} {
    if (limit_ == 0) {
        throw std::invalid_argument{"the history must keep at least one step"};
    }
}

// [snippet:editor-impl]
// Apply first, keep second. If apply throws, the exception leaves run, and
// the parameter `edit` destroys the command on the way out, so the history
// never holds an edit that did not happen.
void Editor::run(std::unique_ptr<EditCommand> edit) {
    if (!edit) {  // a null std::unique_ptr converts to false
        throw std::invalid_argument{"no edit to run"};
    }
    edit->apply(buffer_);  // if this throws, the edit is not kept
    // Move ownership into the history; `edit` is null after this line.
    done_.push_back(std::move(edit));
    if (done_.size() > limit_) {
        done_.pop_front();  // the oldest step can no longer be undone
    }
}

// Undo the newest edit, then forget it. Newest first is what makes each
// undo safe: the text is exactly as that edit's apply left it.
bool Editor::undo() {
    if (done_.empty()) {
        return false;
    }
    done_.back()->undo(buffer_);
    // Removing the std::unique_ptr from the deque destroys the command.
    // (If undo had thrown, this line would not run and the edit would stay.)
    done_.pop_back();
    return true;
}

// One line of text per kept edit, oldest first, for the history list.
std::vector<std::string> Editor::history() const {
    std::vector<std::string> lines;
    for (const auto& edit : done_) {
        lines.push_back(edit->describe());
    }
    return lines;
}
// [/snippet:editor-impl]
