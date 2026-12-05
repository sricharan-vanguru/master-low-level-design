#include "file.hpp"

#include <stdexcept>

namespace lld::raii {

// [snippet:file-impl]
// Acquire: open the file in the member initializer list, then check.
// fopen wants a C string, so path.string() turns the path into a
// std::string and .c_str() gives a pointer to its characters. If fopen
// fails it returns nullptr, and throwing here means the constructor never
// finishes, so no File object exists. (The destructor only runs for objects
// whose constructor finished, so ~File never sees a null handle.)
File::File(const std::filesystem::path& path, const char* mode)
    : handle_(std::fopen(path.string().c_str(), mode)) {
    if (handle_ == nullptr) throw std::runtime_error("cannot open " + path.string());
}

// Release: the only fclose in the class. It also flushes any buffered text
// to disk. No null check is needed, because of the constructor's guarantee.
File::~File() { std::fclose(handle_); }

// fwrite copies text.size() items of 1 byte each from text.data() and
// returns how many it wrote. Fewer than asked for means the write failed,
// so the failure is reported as an exception instead of being ignored.
void File::write(std::string_view text) {
    if (std::fwrite(text.data(), 1, text.size(), handle_) != text.size()) {
        throw std::runtime_error("write failed");
    }
}
// [/snippet:file-impl]

std::string File::read_all() {
    std::string contents;
    char buffer[256];
    std::size_t count = 0;
    while ((count = std::fread(buffer, 1, sizeof buffer, handle_)) > 0) {
        contents.append(buffer, count);
    }
    return contents;
}

}  // namespace lld::raii
