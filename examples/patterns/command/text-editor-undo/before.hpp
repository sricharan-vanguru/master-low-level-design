#pragma once

#include <cstddef>
#include <deque>
#include <string>
#include <string_view>

#include "text_buffer.hpp"

namespace before {

// [snippet:before]
// Undo by saving a copy of the whole text before every edit.
// The editor owns the text (a TextBuffer) and a list of earlier versions of
// it. Each edit first copies the whole current text into that list; undo
// throws the current text away and puts the newest copy back. It is simple
// and correct, but every step costs a full copy of the document.
// `final` means no class may inherit from this one.
class Editor final {
public:
    // Starts with `text` (empty by default) and remembers at most
    // `history_limit` steps (100 by default). `explicit` stops a plain
    // std::string from turning into an Editor by accident. Throws
    // std::invalid_argument if history_limit is 0.
    explicit Editor(std::string text = {}, std::size_t history_limit = 100);

    // Each edit saves a copy of the text, then makes the change. Both throw
    // std::out_of_range (from TextBuffer) if the position or range does not
    // fit the text; then neither the text nor the history changes.
    void insert(std::size_t pos, std::string_view text);
    void erase(std::size_t pos, std::size_t count);
    bool undo();  // false if there is nothing to undo

    const std::string& text() const { return buffer_.text(); }
    std::size_t saved_characters() const;  // the memory the history holds

private:
    void remember(std::string snapshot);  // drops the oldest past the limit

    TextBuffer buffer_;
    // A std::deque is a sequence that can add and remove at both ends
    // cheaply: new copies go on the back, undo takes from the back, and the
    // limit drops the oldest from the front.
    std::deque<std::string> snapshots_;  // the whole text, before each edit
    std::size_t limit_;
};
// [/snippet:before]

}  // namespace before
