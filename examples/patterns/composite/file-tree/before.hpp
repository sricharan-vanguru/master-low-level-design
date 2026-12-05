#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Before: a folder keeps its files and its folders in separate lists.
namespace before {

// [snippet:before]
// A file is plain data: a name and a size. std::uint64_t is an unsigned
// 64-bit whole number, big enough for any real file size. `= 0` gives
// bytes a starting value, so a File made without a size has 0 bytes.
struct File {
    std::string name;
    std::uint64_t bytes = 0;
};

// A folder keeps two separate lists: one for files and one for folders.
// Both hold their elements by value, so a Folder owns everything inside
// it, and copying a Folder copies the whole subtree. A std::vector of
// Folder inside Folder itself is allowed (since C++17) even though
// Folder is not finished yet at that line; it is what lets folders nest.
// Because the two kinds live in different lists, the folder cannot
// remember whether a file or a folder was added first.
struct Folder {
    std::string name;
    std::vector<File> files;
    std::vector<Folder> folders;
};

// How many files are inside `folder`, at every depth. Folders themselves
// are not counted.
std::size_t file_count(const Folder& folder);
// The folder as indented text, one line per entry, two spaces per level
// of depth. `int depth = 0` is a default argument: a caller can write
// listing(home) and the top folder gets depth 0.
std::string listing(const Folder& folder, int depth = 0);
// [/snippet:before]

}  // namespace before
