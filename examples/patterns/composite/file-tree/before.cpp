#include "before.hpp"

#include <cstddef>
#include <string>

namespace before {

// [snippet:before-impl]
// Counts the files in `folder` and in every folder below it. It is
// recursive: it calls itself on each sub-folder, and the calls stop at a
// folder that has no sub-folders. The two kinds are handled differently:
// files are counted from their list, folders are asked through a loop.
std::size_t file_count(const Folder& folder) {
    std::size_t count = folder.files.size();  // the files directly in this folder
    for (const Folder& sub : folder.folders) {
        count += file_count(sub);  // plus every file inside each sub-folder
    }
    return count;
}

// Builds the listing as text: this folder's line ("name/"), then one line
// per file, then each sub-folder's whole listing, one level deeper.
std::string listing(const Folder& folder, int depth) {
    // std::string(n, ' ') is a string of n spaces: two per level of depth.
    // static_cast turns the int depth into the unsigned size type that the
    // string constructor expects (depth is never negative here).
    const std::string indent(static_cast<std::size_t>(depth) * 2, ' ');
    std::string out = indent + folder.name + "/\n";
    // Files are written first, then folders, whatever order they were
    // added in: the two lists cannot be interleaved.
    for (const File& file : folder.files) {  // every function: one loop per kind
        // A file's line is two spaces deeper than its folder's line.
        // std::to_string turns the byte count into text.
        out += indent + "  " + file.name + " (" + std::to_string(file.bytes) + " bytes)\n";
    }
    for (const Folder& sub : folder.folders) {
        out += listing(sub, depth + 1);  // the sub-folder lists itself, one level deeper
    }
    return out;
}
// [/snippet:before-impl]

}  // namespace before
