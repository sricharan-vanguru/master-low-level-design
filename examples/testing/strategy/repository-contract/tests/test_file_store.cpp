#include "store.hpp"
#include "store_contract.hpp"
#include "support.hpp"

#include <lld_test.hpp>

#include <filesystem>
#include <fstream>
#include <memory>
#include <vector>

using namespace std::chrono_literals;
using lockers::FileStore;
using lockers::Reservation;
using lockers::testing::TempFile;

// [snippet:file-contract]
// Same contract, but each fresh store needs its own new file. `[&files]`
// lets the lambda use the `files` vector by reference, so each call adds
// a TempFile to it. The vector lives until the end of the test, after
// every store, so each file is removed only when all the checks are done.
// TempFile cannot be copied or moved, so the vector holds unique_ptrs to
// TempFiles instead of TempFiles themselves.
LLD_TEST(file_store_keeps_the_store_contract) {
    std::vector<std::unique_ptr<TempFile>> files;  // each store gets a new file
    lockers::testing::check_store_contract([&files] {
        files.push_back(std::make_unique<TempFile>());
        // files.back() is the TempFile just added. FileStore copies the
        // path, and no file exists yet, so the store starts empty.
        return std::make_unique<FileStore>(files.back()->path());
    });
}
// [/snippet:file-contract]

// [snippet:file-specific]
// What only a file store promises, so only its own tests check it.
// TempFile (from tests/support.hpp) picks a unique path and removes the
// file when the test ends, even if a check fails.

// Write through one FileStore, let it be destroyed, then open a second
// one on the same file: it must hold exactly what was left, the one
// reservation that was not removed.
LLD_TEST(reservations_survive_reopening_the_file) {
    const TempFile file;
    {  // the first store exists only inside these braces
        FileStore store(file.path());
        store.add({"ABC234", 2, 600min});
        store.add({"XYZ789", 1, 900min});
        store.remove("XYZ789");
    }  // the first store is destroyed here; only the file remains
    const FileStore reopened(file.path());
    LLD_CHECK_EQ(reopened.all().size(), std::size_t{1});
    const Reservation expected{"ABC234", 2, 600min};
    LLD_CHECK(reopened.find("ABC234") == expected);
}

// A good line followed by a bad one: opening the store must throw rather
// than quietly keep the first reservation and drop the rest.
LLD_TEST(a_malformed_file_is_refused_not_half_loaded) {
    const TempFile file;
    // A temporary std::ofstream: it opens the file, writes the two lines,
    // and closes the file at the end of this statement.
    std::ofstream(file.path()) << "ABC234 2 600\nthis is not a reservation\n";
    LLD_CHECK_THROWS(FileStore{file.path()}, std::runtime_error);
}

// Make every save fail, then check that neither a refused add nor a
// refused remove changed the store in memory or the file on disk.
LLD_TEST(a_failed_save_changes_neither_the_file_nor_the_store) {
    const TempFile file;
    FileStore store(file.path());
    store.add({"ABC234", 2, 600min});
    // A directory where the temporary file should go makes the next save fail.
    // std::filesystem::path(file.path()) makes a copy of the path, and
    // `+= ".tmp"` adds the suffix to that copy, not to the TempFile.
    std::filesystem::create_directory(std::filesystem::path(file.path()) += ".tmp");

    LLD_CHECK_THROWS(store.add({"XYZ789", 1, 900min}), std::runtime_error);
    LLD_CHECK(!store.find("XYZ789"));
    LLD_CHECK_THROWS(store.remove("ABC234"), std::runtime_error);
    LLD_CHECK(store.find("ABC234").has_value());  // the failed remove kept it
    // A second store, opened on the file, sees only the first reservation.
    LLD_CHECK_EQ(FileStore(file.path()).all().size(), std::size_t{1});
}
// [/snippet:file-specific]
