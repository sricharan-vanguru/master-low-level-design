#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "result.hpp"

namespace memfs {

// [snippet:path]
// Splits an absolute path into its parts, without looking at the tree.
//   "/docs//notes/./a.txt/"  ->  {"docs", "notes", ".", "a.txt"}
//   "/"                      ->  {}            (no parts: the root itself)
// Rules:
//   - The path must start with '/'. There is no current directory, so a
//     relative path such as "docs/a.txt" is refused (invalid_path).
//   - Repeated slashes and a trailing slash are ignored: an empty part
//     between two slashes is skipped, never treated as a name.
//   - "." and ".." are kept. Only the walk through the tree can tell what
//     ".." means, because "/docs/.." is the root only if /docs is a directory.
//   - An empty path, or one holding a '\0' byte, is refused (invalid_path).
[[nodiscard]] Result<std::vector<std::string>> split_path(std::string_view path);

// True if `name` may name a file or directory: not empty, not "." or "..",
// and holding neither '/' (which separates parts) nor '\0'. A part split
// from a path never holds either, but the rule is written in full so that
// it is right wherever a name is checked (consistent() checks every name).
[[nodiscard]] bool is_valid_name(std::string_view name) noexcept;

// "/" + name below the root, otherwise parent + "/" + name.
[[nodiscard]] std::string join(std::string_view parent, std::string_view name);
// [/snippet:path]

}  // namespace memfs
