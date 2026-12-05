#pragma once

#include <cstddef>
#include <string>
#include <string_view>

// [snippet:buffer]
// The text being edited. It knows nothing about undo.
// In Command-pattern terms this is the "receiver": the object the commands
// act on. It offers two edits, and each one checks first and then either
// makes the whole change or throws without changing anything.
class TextBuffer final {
public:
    TextBuffer() = default;  // an empty text
    // Takes the string by value and moves it into the member, so a caller
    // who passes a temporary string pays for no copy.
    explicit TextBuffer(std::string text) : text_{std::move(text)} {}

    // Puts `text` in front of the character at `pos`. `pos` may equal the
    // length, which appends at the end. std::string_view is a read-only
    // look at someone else's characters, so passing it copies nothing.
    // Throws std::out_of_range if `pos` is past the end; then nothing changes.
    void insert(std::size_t pos, std::string_view text);
    // Removes `count` characters at `pos` and returns them. Throws
    // std::out_of_range if the range does not fit; then nothing changes.
    // Returning the removed characters is what lets an erase be undone.
    std::string erase(std::size_t pos, std::size_t count);

    const std::string& text() const { return text_; }

private:
    std::string text_;
};
// [/snippet:buffer]
