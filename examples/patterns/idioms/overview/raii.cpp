#include "raii.hpp"

#include <array>
#include <stdexcept>

// [snippet:raii-impl]
// std::tmpfile opens a new file for reading and writing, or returns
// nullptr if it cannot. The unique_ptr takes ownership of the pointer at
// once, in the member initializer, so there is no moment when the file
// is open but not owned.
TempFile::TempFile() : file_{std::tmpfile()} {
    // Refuse to construct a TempFile without a file, so every TempFile that
    // exists holds an open one. Nothing leaks: the unique_ptr holds nullptr,
    // and the deleter is not called for a null pointer.
    if (!file_) {
        throw std::runtime_error{"TempFile: cannot create a temporary file"};
    }
}

// Appends at the end of the file, wherever the last read left the file
// position.
void TempFile::write(std::string_view text) {
    if (text.empty()) {
        return;  // nothing to write: do not touch the file at all
    }
    // Seeking is required between reading and writing the same C stream.
    // file_.get() lends the raw FILE* to the library function without giving up
    // ownership. fseek(..., 0, SEEK_END) moves to 0 bytes from the end.
    if (std::fseek(file_.get(), 0, SEEK_END) != 0) {
        throw std::runtime_error{"TempFile: cannot go to the end"};
    }
    // fwrite writes text.size() items of 1 byte each and returns how many it
    // wrote; anything less than all of them is a failure.
    if (std::fwrite(text.data(), 1, text.size(), file_.get()) != text.size()) {
        throw std::runtime_error{"TempFile: write failed"};
    }
}

// Reads the whole file from the start, 256 bytes at a time. Not const,
// because reading moves the file position.
std::string TempFile::read_all() {
    std::FILE* file = file_.get();  // borrowed: the unique_ptr still owns it
    if (std::fseek(file, 0, SEEK_SET) != 0) {  // also ends any writing
        throw std::runtime_error{"TempFile: cannot go back to the start"};
    }
    std::string text;
    std::array<char, 256> chunk{};
    std::size_t count = 0;
    // fread fills up to 256 bytes of chunk and returns how many it read. The
    // assignment inside the condition stores that count and tests it: the
    // loop stops when a read returns 0, at the end of the file or on an
    // error. Only the first `count` bytes of chunk are appended.
    while ((count = std::fread(chunk.data(), 1, chunk.size(), file)) > 0) {
        text.append(chunk.data(), count);
    }
    // A read of 0 does not say which it was; ferror tells an error apart
    // from a normal end of file.
    if (std::ferror(file) != 0) {
        throw std::runtime_error{"TempFile: read failed"};
    }
    return text;
}
// [/snippet:raii-impl]
