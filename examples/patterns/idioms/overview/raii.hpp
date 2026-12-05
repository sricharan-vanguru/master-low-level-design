#pragma once

#include <cstdio>
#include <memory>
#include <string>
#include <string_view>

// [snippet:raii]
// RAII: the constructor acquires a C file handle, and the destructor (here,
// the unique_ptr's deleter) releases it on every path out of the scope.
// TempFile writes no destructor, copy, or move of its own (the "rule of
// zero"): the unique_ptr member makes it move-only and closes the file.
class TempFile {
public:
    // Opens a new temporary file, which the system removes when it is closed.
    // Throws std::runtime_error if it cannot be created.
    TempFile();

    // Appends text. Throws std::runtime_error if it cannot be written.
    void write(std::string_view text);

    // Everything written so far. Throws std::runtime_error on a read error.
    std::string read_all();

private:
    // The deleter: what the unique_ptr calls instead of `delete` when it
    // lets go of a non-null pointer. A FILE* from <cstdio> must be
    // released with std::fclose, never with delete. operator() makes a
    // Close object callable like a function. The result of fclose is
    // ignored, because a destructor has no good way to report it.
    struct Close {
        void operator()(std::FILE* file) const noexcept { std::fclose(file); }
    };
    // The second template argument names the deleter type. The unique_ptr
    // owns the open file: exactly one TempFile holds it at a time.
    std::unique_ptr<std::FILE, Close> file_;  // never null, unless moved from
};
// [/snippet:raii]
