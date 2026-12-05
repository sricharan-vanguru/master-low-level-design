#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

#include "text_buffer.hpp"

namespace fn {

// [snippet:function-form]
// An edit as two functions and a label, with no class hierarchy.
// std::function<void(TextBuffer&)> can hold anything that can be called
// with a TextBuffer& and returns nothing: here, always a lambda. An empty
// std::function holds nothing and converts to false.
struct Edit {
    std::string description;
    std::function<void(TextBuffer&)> apply;
    std::function<void(TextBuffer&)> undo;
};

// Each builds an Edit whose two lambdas do the work; nothing runs yet.
Edit insert_text(std::size_t pos, std::string text);
Edit erase_text(std::size_t pos, std::size_t count);

// The same invoker idea as the class version: apply, then keep, and undo
// the newest first. It stores Edit values directly; no pointers are needed,
// because every Edit has the same type.
class Editor final {
public:
    explicit Editor(std::string text = {}) : buffer_{std::move(text)} {}

    void run(Edit edit);  // throws std::invalid_argument if a function is empty
    bool undo();
    const std::string& text() const { return buffer_.text(); }

private:
    TextBuffer buffer_;
    std::vector<Edit> done_;  // no limit, to keep the sketch short
};
// [/snippet:function-form]

}  // namespace fn
