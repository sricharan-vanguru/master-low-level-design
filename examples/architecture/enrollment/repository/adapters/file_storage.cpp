#include "file_storage.hpp"

#include <fstream>
#include <stdexcept>
#include <utility>

#include "file_format.hpp"
#include "staged_unit_of_work.hpp"

namespace adapters {

FileStorage::FileStorage(std::filesystem::path path) : path_{std::move(path)} {
    if (!std::filesystem::exists(path_)) return;  // a new store starts empty
    std::ifstream in{path_};
    if (!in) throw std::runtime_error{"cannot read " + path_.string()};
    tables_ = read_tables(in);
}

std::unique_ptr<store::UnitOfWork> FileStorage::begin() {
    return std::make_unique<StagedUnitOfWork>(tables_,
                                              [this](const Tables& changes) { keep(changes); });
}

// [snippet:keep]
// The keep function a FileStorage unit of work calls from commit. Each step
// either finishes or throws, and nothing visible changes until the rename.
void FileStorage::keep(const Tables& changes) {
    // Step 1: the new content, built in memory. tables_ is copied into
    // merged's parameter, so tables_ itself is not changed.
    Tables next = merged(tables_, changes);
    // Step 2: a temporary file next to the real one, such as
    // "enrollment_store.txt.tmp". += on a path appends text to the name.
    std::filesystem::path temporary = path_;
    temporary += ".tmp";
    // The braces make a scope just for the stream (an RAII object): at the
    // closing brace `out` is destroyed, even if an exception is thrown.
    {
        // std::ios::trunc empties the file first if it already exists, so
        // a .tmp left by an earlier failed commit is overwritten.
        std::ofstream out{temporary, std::ios::trunc};
        write_tables(out, next);
        // Close first, then check: close flushes the last buffered text,
        // and a failure while flushing is only seen afterwards. If the
        // file never opened (such as a missing directory), the stream has
        // already failed and this check catches that too.
        out.close();
        if (!out) throw std::runtime_error{"cannot write " + temporary.string()};
    }
    // Step 3: replace the real file with the temporary one in one step.
    // If it throws, the old file is still in place and tables_ unchanged.
    std::filesystem::rename(temporary, path_);  // throws std::filesystem::filesystem_error
    // Step 4: only now does memory follow the file. Moving `next` hands its
    // maps over instead of copying them.
    tables_ = std::move(next);                   // the file changed, so the copy in memory follows
}
// [/snippet:keep]

}  // namespace adapters
