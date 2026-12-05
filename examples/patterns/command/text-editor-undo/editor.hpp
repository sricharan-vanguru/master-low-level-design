#pragma once

#include <cstddef>
#include <deque>
#include <memory>
#include <string>
#include <vector>

#include "edit_command.hpp"
#include "text_buffer.hpp"

// [snippet:editor]
// Runs edits and keeps the ones it may need to undo.
// This is the "invoker": it owns the text and the history, but it has no
// insert or erase of its own. It only calls apply, undo, and describe
// through the EditCommand interface, so a new kind of edit needs no change
// here.
class Editor final {
public:
    // Throws std::invalid_argument if history_limit is 0.
    explicit Editor(std::string text = {}, std::size_t history_limit = 100);

    // Applies the edit, then keeps it. If apply throws, nothing is kept.
    // The std::unique_ptr is taken by value, so the caller must hand the
    // command over (with std::move, or straight from std::make_unique), and
    // the editor becomes its owner. Throws std::invalid_argument if it is null.
    void run(std::unique_ptr<EditCommand> edit);
    bool undo();  // false if there is nothing to undo

    std::vector<std::string> history() const;  // oldest first
    const std::string& text() const { return buffer_.text(); }

private:
    TextBuffer buffer_;
    // The edits that ran, each owned by its std::unique_ptr. A deque, because
    // undo removes from the back and the limit removes from the front.
    std::deque<std::unique_ptr<EditCommand>> done_;  // newest at the back
    std::size_t limit_;
};
// [/snippet:editor]
