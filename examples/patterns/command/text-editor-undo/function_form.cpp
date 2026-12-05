#include "function_form.hpp"

#include <memory>
#include <stdexcept>
#include <utility>

namespace fn {

// [snippet:function-form-impl]
// The length and the label are worked out first, while `text` still holds
// the characters; the lambda below then moves `text` into itself.
Edit insert_text(std::size_t pos, std::string text) {
    const std::size_t length = text.size();
    std::string label = "insert \"" + text + "\" at " + std::to_string(pos);
    // The braces build the Edit member by member: description, apply, undo.
    // apply: [pos, text = std::move(text)] stores a copy of pos and moves
    // the string into the lambda, so the lambda owns its own text.
    // undo: needs only the position and the length to erase.
    return {std::move(label),
            [pos, text = std::move(text)](TextBuffer& buffer) { buffer.insert(pos, text); },
            [pos, length](TextBuffer& buffer) { buffer.erase(pos, length); }};
}

// apply learns the erased text and undo needs it, so the two lambdas must
// share it. A class would use a data member; here it is a shared_ptr.
// Both lambdas capture a copy of the shared_ptr `erased`, so both point at
// one string, which lives as long as either lambda does. apply writes the
// removed characters into it (*erased is the string itself); undo reads
// them back. The label is made now, before anything is erased, so it can
// give only the count, not the characters.
Edit erase_text(std::size_t pos, std::size_t count) {
    auto erased = std::make_shared<std::string>();  // one empty string, shared
    return {"erase " + std::to_string(count) + " at " + std::to_string(pos),
            [pos, count, erased](TextBuffer& buffer) { *erased = buffer.erase(pos, count); },
            [pos, erased](TextBuffer& buffer) { buffer.insert(pos, *erased); }};
}
// [/snippet:function-form-impl]

void Editor::run(Edit edit) {
    if (!edit.apply || !edit.undo) {
        throw std::invalid_argument{"an edit needs both apply and undo"};
    }
    edit.apply(buffer_);
    done_.push_back(std::move(edit));
}

bool Editor::undo() {
    if (done_.empty()) {
        return false;
    }
    done_.back().undo(buffer_);
    done_.pop_back();
    return true;
}

}  // namespace fn
