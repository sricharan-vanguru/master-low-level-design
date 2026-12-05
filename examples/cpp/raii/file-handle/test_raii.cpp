#include "file.hpp"
#include "maintenance.hpp"

#include <lld_test.hpp>

#include <filesystem>
#include <stdexcept>
#include <string>

using lld::raii::Catalog;
using lld::raii::File;
using lld::raii::MaintenanceWindow;

namespace {

std::filesystem::path temp_file(const char* name) {
    return std::filesystem::temp_directory_path() / name;
}

}  // namespace

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure if
// the condition is false; LLD_CHECK_EQ(actual, expected) records one if the
// two values are not equal, and prints both. LLD_CHECK_THROWS(expression,
// type) fails unless the expression throws that type of exception. They
// come from the site's small test header, lld_test.hpp. temp_file(name),
// defined above, is a path with that name in the temporary directory.

// Writes inside an inner block, so `file` is destroyed at the closing
// brace. Reading the file back afterwards proves the destructor closed it
// and flushed the buffered "hello\n" to disk.
LLD_TEST(destructor_closes_and_flushes) {
    const auto path = temp_file("lld_raii_test_flush.txt");
    {
        File file(path, "w");
        file.write("hello\n");
    }  // closed here
    // A temporary File opens the file again, this time for reading.
    LLD_CHECK_EQ(File(path, "r").read_all(), std::string("hello\n"));
    std::filesystem::remove(path);
}

// The same, but the block is left by an exception instead of by reaching
// its end. The first line being on disk proves ~File still ran.
LLD_TEST(file_is_closed_when_an_exception_leaves_the_scope) {
    const auto path = temp_file("lld_raii_test_throw.txt");
    try {
        File file(path, "w");
        file.write("first line\n");
        throw std::runtime_error("interrupted");
    } catch (const std::runtime_error&) {
        // Empty on purpose: the test only needs the exception to leave the
        // try block. `file` was destroyed before this block started.
    }
    LLD_CHECK_EQ(File(path, "r").read_all(), std::string("first line\n"));
    std::filesystem::remove(path);
}

// The directory "lld_raii_no_such_dir" does not exist, so opening a file
// inside it for reading fails, and the constructor must throw rather than
// create a File with no handle.
LLD_TEST(opening_a_missing_file_throws) {
    LLD_CHECK_THROWS(File(temp_file("lld_raii_no_such_dir") / "x.txt", "r"),
                     std::runtime_error);
}

// The exercise answer: the guard switches maintenance on while it exists
// and off when it is destroyed, both at the end of a block and when an
// exception leaves the block.
LLD_TEST(maintenance_ends_on_every_path) {
    Catalog catalog;
    {
        const MaintenanceWindow window(catalog);
        LLD_CHECK(catalog.in_maintenance());  // on while the guard lives
    }
    LLD_CHECK(!catalog.in_maintenance());     // off after the closing brace

    try {
        const MaintenanceWindow window(catalog);
        throw std::runtime_error("reindex failed");
    } catch (const std::runtime_error&) {
    }
    LLD_CHECK(!catalog.in_maintenance());     // off after an exception too
}
// [/snippet:tests]
