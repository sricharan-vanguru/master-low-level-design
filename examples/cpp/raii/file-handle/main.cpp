#include "file.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>

using lld::raii::File;

// [snippet:usage]
// The same report as the flawed version, written with a File. When
// `fail_halfway` is true it throws after the first line, standing in for any
// failure in the middle of the work. There is no close call anywhere: the
// local object `report` closes the file however this function is left.
void write_report(const std::filesystem::path& path, bool fail_halfway) {
    File report(path, "w");                 // acquire
    report.write("loans: 3\n");
    // Throwing leaves the function here. On the way out, C++ destroys the
    // local `report`, so ~File runs and closes the file (stack unwinding).
    if (fail_halfway) throw std::runtime_error("lost connection to the catalog");
    report.write("overdue: 1\n");
}                                           // release: ~File closes the file

int main() {
    // A file name in the system's temporary directory. The `/` operator
    // joins two parts of a std::filesystem::path.
    const auto path = std::filesystem::temp_directory_path() / "lld_raii_report.txt";

    write_report(path, false);
    // File(path, "r") with no variable name is a temporary: it opens the
    // file, read_all() reads it, and the temporary is destroyed (closing
    // the file) at the end of this statement.
    std::cout << "complete report:\n" << File(path, "r").read_all();

    try {
        write_report(path, true);
    } catch (const std::runtime_error& error) {
        // By the time this catch block runs, `report` inside write_report
        // has already been destroyed and the file closed.
        std::cout << "failed: " << error.what() << '\n';
    }
    // The file was still closed (and its buffered text written) on the way out.
    // So the file holds the first line only.
    std::cout << "partial report:\n" << File(path, "r").read_all();

    std::filesystem::remove(path);  // delete the temporary file
}
// [/snippet:usage]
