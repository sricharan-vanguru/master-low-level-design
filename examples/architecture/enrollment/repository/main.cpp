#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>

#include "commands.hpp"
#include "file_storage.hpp"
#include "registry.hpp"

namespace {

template <typename Script>
void run(app::Registry& registry, const Script& script) {
    for (const std::string_view line : script) {
        std::cout << "> " << line << '\n';
        const std::string reply = app::run_command(registry, line);  // may print notifications first
        std::cout << reply << '\n';
    }
}

}  // namespace

// [snippet:main]
// Shows that the data survives a "restart": the first script runs against
// a FileStorage, the file is printed, then a brand-new FileStorage reads
// the same file and the second script carries on from there. run (defined
// above this region) prints each command after "> " and then its reply.
int main() {
    // The store is a file in the current directory. Start without one, so
    // every run prints the same.
    const std::filesystem::path path = "enrollment_store.txt";
    std::filesystem::remove(path);  // removes the file if it exists; no error if not

    constexpr std::string_view first_run[] = {
        "course CS101 2 Software Design",
        "course MA101 30 Linear Algebra",
        "student S1",
        "student S2",
        "student S3",
        "enroll S1 CS101",
        "enroll S2 CS101",
        "enroll S3 CS101",
        "enroll S3 MA101",
    };
    constexpr std::string_view second_run[] = {
        "report CS101",
        "drop S1 CS101",
        "enroll S3 CS101",
        "report CS101",
        "load S3",
    };

    // A block, so the storage and registry are destroyed at its closing
    // brace. The registry is declared second, so it is destroyed first,
    // while the storage it points at still exists.
    {
        adapters::FileStorage storage{path};  // no file yet: starts empty
        app::Registry registry{storage, std::cout};
        run(registry, first_run);
    }  // the program "stops": the storage and registry are gone, the file stays

    std::cout << "--- " << path.string() << " ---\n";
    // Print the whole file: the two istreambuf_iterators mean "from the
    // first character of the file" and (the `{}`) "to its end", and the
    // string is built from every character in between.
    std::ifstream file{path};
    std::cout << std::string{std::istreambuf_iterator<char>{file}, {}};
    std::cout << "--- restart ---\n";

    {
        adapters::FileStorage storage{path};  // reads the file again
        app::Registry registry{storage, std::cout};
        run(registry, second_run);
    }
    std::filesystem::remove(path);  // tidy up, so the next run starts clean too
}
// [/snippet:main]
