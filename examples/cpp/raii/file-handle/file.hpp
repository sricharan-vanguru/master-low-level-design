// CPP-06 example: RAII. A File object owns an open C file handle; its
// destructor closes the handle on every path out of the owning scope,
// including when an exception is thrown.
//
// Ownership: File exclusively owns its FILE*. It cannot be copied (two
// owners would close the handle twice); moving is covered in the copy and
// move semantics lesson. Thread safety: none.
#pragma once

#include <cstdio>
#include <filesystem>
#include <string>
#include <string_view>

namespace lld::raii {

// [snippet:file]
// An open file, owned by one object. Creating a File opens the file;
// destroying the File closes it. That pairing is the whole idea of RAII:
// the cleanup is in the destructor, and C++ runs the destructor on every
// path out of the scope that holds the File, so no path can forget it.
// Invariant: handle_ is a valid open file for the whole lifetime of a File.
class File {
public:
    // Acquires the resource. Throws std::runtime_error if the file cannot be
    // opened, so a File that exists always holds an open handle.
    // `mode` is a C mode string: "w" to write (creating or emptying the
    // file), "r" to read an existing file.
    File(const std::filesystem::path& path, const char* mode);
    // Releases the resource, whatever the reason the scope ended.
    ~File();

    // `= delete` removes the copy constructor and copy assignment, so any
    // attempt to copy a File is a compile error. A copy would hold the
    // same handle, and both destructors would close it: a double release.
    File(const File&) = delete;             // one owner only
    File& operator=(const File&) = delete;

    // Writes `text` at the current position. std::string_view is a cheap
    // read-only view of someone else's characters (here, often a string
    // literal), so nothing is copied to pass it in.
    // Throws std::runtime_error if the write fails.
    void write(std::string_view text);
    // Reads the remaining contents of the file.
    [[nodiscard]] std::string read_all();

private:
    // A raw pointer to the C library's file handle. File owns it: this
    // object, and only this object, will pass it to fclose.
    std::FILE* handle_;
};
// [/snippet:file]

}  // namespace lld::raii
