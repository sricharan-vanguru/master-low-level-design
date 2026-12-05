#pragma once

#include <filesystem>
#include <memory>

#include "repositories.hpp"
#include "tables.hpp"

namespace adapters {

// [snippet:file]
// Keeps everything in one text file. A text file cannot be changed in
// place, so commit writes the whole new content to a temporary file next
// to it and renames that over the old one. The rename replaces the file
// in one step, so a reader sees the old content or the new, never half
// of each.
class FileStorage final : public store::Storage {
public:
    // Reads `path` if it exists. Throws std::runtime_error if it cannot be
    // read or a line breaks the format or a rule. If it throws, no
    // FileStorage exists, so nothing can use half-read data.
    explicit FileStorage(std::filesystem::path path);

    // Like MemoryStorage: a new unit of work over tables_, whose commit
    // calls keep. The storage must outlive the unit of work.
    std::unique_ptr<store::UnitOfWork> begin() override;

private:
    // Writes the merged content to the file and only then updates tables_.
    // Throws if the file could not be written or renamed; then neither the
    // file nor tables_ has changed (a .tmp file may be left behind).
    void keep(const Tables& changes);

    std::filesystem::path path_;
    Tables tables_;  // the file's content, as last read or written
};
// [/snippet:file]

}  // namespace adapters
