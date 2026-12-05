#include "text_buffer.hpp"

#include <stdexcept>

void TextBuffer::insert(std::size_t pos, std::string_view text) {
    if (pos > text_.size()) {
        throw std::out_of_range{"position " + std::to_string(pos) + " is past the end"};
    }
    text_.insert(pos, text);
}

std::string TextBuffer::erase(std::size_t pos, std::size_t count) {
    if (pos > text_.size() || count > text_.size() - pos) {
        throw std::out_of_range{"cannot erase " + std::to_string(count) + " at " +
                                std::to_string(pos)};
    }
    std::string erased = text_.substr(pos, count);
    text_.erase(pos, count);
    return erased;
}
