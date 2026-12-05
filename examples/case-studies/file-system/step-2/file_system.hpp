#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "node.hpp"
#include "path.hpp"
#include "result.hpp"

namespace memfs {

enum class Kind { file, directory };

// One line of ls. Step 2 adds the size: a file's byte count, or the total
// below a directory.
struct Entry {
    std::string name;
    Kind kind;
    std::size_t size;
};

// One line of a path-resolution trace: the part that was read, and where
// the walk is after reading it (an absolute path), or "error: " and the
// reason if the walk stopped there.
struct Step {
    std::string part;
    std::string outcome;
};

enum class Parents { must_exist, create };   // mkdir; create is like mkdir -p
enum class WriteMode { overwrite, append };  // write: like > and >> in a shell
enum class Recursive { no, yes };            // rm; yes is like rm -r

// [snippet:file-system]
// An in-memory file system: a tree of directories and files under one
// root. Every operation takes an absolute path (see split_path).
//
// Every operation either does all of its work or none of it. Each one
// first checks everything that could make it refuse, and changes nothing
// until all checks have passed. Anything that allocates memory (a new
// node, a new name) is built before the first change, so running out of
// memory leaves the tree as it was. The change itself is then a step that
// cannot fail, or one standard-library call that either happens in full
// or not at all.
//
// The FileSystem cannot be copied or moved. Its root is a member, and
// every child of the root points back at that member; moving the
// FileSystem would move the root and leave those pointers dangling.
class FileSystem {
public:
    FileSystem() = default;
    FileSystem(const FileSystem&) = delete;
    FileSystem& operator=(const FileSystem&) = delete;

    // Creates a directory. With Parents::must_exist the parent must exist
    // and the name must be free. With Parents::create, missing directories
    // on the way are created too, and a directory that already exists is
    // fine; the parts still to be created must then be plain names.
    Status mkdir(std::string_view path, Parents parents = Parents::must_exist);

    // A directory's children sorted by name (byte order: "B" before "a"),
    // or, for a file, the file alone.
    [[nodiscard]] Result<std::vector<Entry>> ls(std::string_view path) const;

    // Creates the file, or replaces (overwrite) or extends (append) its
    // bytes. The parent directory must already exist. Step 2: refused
    // (quota_exceeded) if the bytes it adds would put any directory from
    // the parent up to the root over its quota.
    Status write(std::string_view path, std::string_view data,
                 WriteMode mode = WriteMode::overwrite);

    [[nodiscard]] Result<std::string> read(std::string_view path) const;

    // Renames or moves a file or directory. `to` is the new full path. The
    // rule against overwriting: mv never replaces anything. If `to` exists
    // at all, file or directory, mv refuses with already_exists; it does
    // not move into an existing directory the way the shell's mv does.
    // Step 2: refused (quota_exceeded) if the moved bytes would put a
    // directory above the destination over its quota.
    Status mv(std::string_view from, std::string_view to);

    // Removes a file, or a directory that is empty. With Recursive::yes a
    // directory goes with everything below it.
    Status rm(std::string_view path, Recursive recursive = Recursive::no);

    // Step 2. The size of a file (its byte count) or of a directory (the
    // sum of all file bytes below it).
    [[nodiscard]] Result<std::size_t> size(std::string_view path) const;

    // Step 2. Sets (or, with std::nullopt, removes) the most bytes the
    // directory at `path` may hold below it. A quota smaller than what the
    // directory already holds is refused (quota_exceeded), so every
    // directory is always within its quota.
    Status set_quota(std::string_view path, std::optional<std::size_t> limit);

    // Step 2. The absolute paths of everything below the directory `start`
    // whose name matches `pattern` (see matches). `start` itself is not a
    // candidate. The order is fixed: depth first, a directory before what
    // is inside it, and the children of a directory in name order.
    [[nodiscard]] Result<std::vector<std::string>> search(std::string_view start,
                                                          std::string_view pattern) const;

    // How `path` is resolved, one part at a time. For teaching and tests.
    [[nodiscard]] std::vector<Step> trace(std::string_view path) const;

    // True if every node's parent pointer names the directory that owns
    // it, every directory's cached size equals the sum recomputed from its
    // files, and no directory is over its quota. For tests: it should hold
    // after every operation.
    [[nodiscard]] bool consistent() const;

private:
    // Where a walk ended, and how many parts it followed to get there.
    struct Reached {
        const Node* node;
        std::size_t used;
    };
    enum class OnMissing { refuse, stop };

    // The directory a change applies to, and the name inside it.
    struct Target {
        Node* parent;  // always a directory
        std::string name;
    };

    [[nodiscard]] Result<Reached> walk(const std::vector<std::string>& parts, OnMissing missing,
                                       std::vector<Step>* trace = nullptr) const;
    [[nodiscard]] Result<const Node*> locate(std::string_view path) const;
    [[nodiscard]] Result<Target> target(std::vector<std::string> parts);
    [[nodiscard]] Node& mutable_node(const Node& node);

    Node root_{nullptr, Directory{}};
};
// [/snippet:file-system]

}  // namespace memfs
