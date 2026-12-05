#include "path.hpp"

#include <cstddef>

namespace memfs {

Result<std::vector<std::string>> split_path(std::string_view path) {
    if (path.empty()) return Failure{Error::invalid_path, "the path is empty"};
    if (path.front() != '/') {
        return Failure{Error::invalid_path,
                       "'" + std::string{path} + "' does not start with '/' (paths are absolute)"};
    }
    if (path.find('\0') != std::string_view::npos) {
        return Failure{Error::invalid_path, "the path holds a '\\0' byte"};
    }
    std::vector<std::string> parts;
    // Loop invariant: `start` is the index just after a '/'. Each pass takes
    // the text up to the next '/' (or the end) as one part.
    std::size_t start = 1;
    while (start <= path.size()) {
        std::size_t slash = path.find('/', start);
        if (slash == std::string_view::npos) slash = path.size();
        // An empty part comes from "//" or a trailing '/': skip it.
        if (slash > start) parts.emplace_back(path.substr(start, slash - start));
        start = slash + 1;
    }
    return parts;
}

bool is_valid_name(std::string_view name) noexcept {
    if (name.empty() || name == "." || name == "..") return false;
    // find_first_of with a two-character set: the string literal "/\0" would
    // stop at the '\0', so the set is given with an explicit length of 2.
    return name.find_first_of(std::string_view{"/\0", 2}) == std::string_view::npos;
}

std::string join(std::string_view parent, std::string_view name) {
    std::string result{parent};
    if (result != "/") result += '/';
    result += name;
    return result;
}

}  // namespace memfs
